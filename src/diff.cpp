#include "../include/diff.h"
#include "../include/report.h"
#include "../include/log.h"
#include "../include/variables.h"

#include <errno.h>

// TODO: how to collect constants like e, pi and etc

static treeElem_t MakeConstValue(constValue_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeOperValue(operValue_t value);

static struct treeNode_t * CopySubTree(const treeNode_t * node);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                       treeNode_t * left, treeNode_t * right,
                                       const DiffContext * ctx);

static bool DependsOnVar(const treeNode_t * node, varId_t diffId);

struct OptimizationContext {
    const binTree * tree;
    const DiffContext * ctx;
    size_t step;
    bool is_tree_changed;
};

static void  WriteOptimizationStep(OptimizationContext * report, const char * message);
static err_t FoldConstant(treeNode_t * node, constValue_t * result, OptimizationContext * report);
static err_t ConstElimination(treeNode_t * node, constValue_t * result, OptimizationContext * report);
static err_t EliminateOneConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                               OptimizationContext * report);
static err_t EliminateZeroConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                                OptimizationContext * report);

static err_t EliminateZeroAdd(treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateZeroSub(treeNode_t * node, treeNode_t * alive_child);
static err_t ReplaceWithZero(treeNode_t * node, treeNode_t * elim_child);
static err_t EliminateZeroDeg(treeNode_t * node, treeNode_t * elim_child);
static err_t EliminateOneMul (treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateOneDiv (treeNode_t * node);
static err_t EliminateOneDeg (treeNode_t * node);

static err_t Factorial(size_t n, constValue_t * result);

err_t DiffContextCtor(DiffContext * ctx, const binTree * tree,
                      const CmdArguments * args, varId_t diffId,
                      const varTable_t * table) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(ctx);
    ASSERT(args);
    ASSERT(table);
    if (!IsIdPossible(diffId, table)) return ERR_DIF_CTOR;

    err_t htmlStat = PrepareHTML(&ctx->logStream);
    IS_ERR_OK(htmlStat);

    err_t reportStat = ReportOpen(&ctx->reportStream,
                                 (args->reportFile == NULL) ?
                                    DEFAULT_OUTPUT : args->reportFile);
    if (reportStat != ERR_OK) {
        fclose(ctx->logStream);
        ctx->logStream = NULL;
        return reportStat;
    }

    ctx->sourceRoot = tree->ficPointer->left;
    ctx->table = table;

    ctx->diffId       = diffId;
    ctx->drawGraph    = args->drawGraph;
    ctx->drawTangent  = args->drawTangent;
    ctx->tangentPoint = args->tangentPoint;

    return ERR_OK;
}

err_t DiffContextDtor(DiffContext * ctx) {

    ASSERT(ctx);

    err_t logStat = ERR_OK;
    if (ctx->logStream && fclose(ctx->logStream) != 0) logStat = ERR_FILEWRITE;
    ctx->logStream = NULL;

    err_t closeStat = ReportClose(ctx->reportStream);
    ctx->reportStream = NULL;
    IS_ERR_OK(closeStat);

    if (ctx->drawGraph) {
        // fclose(ctx->file_formula);
    }

    return logStat;
}

err_t WriteDifReport(DiffContext * ctx, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(result->ficPointer);

    FILE * report = ctx->reportStream;

    WriteTexTitle(report, "Вычислим легкую производную.");

    BEGIN_EQUATION((report));
    WriteTexFormula(report, ctx->sourceRoot, ctx->table);
    END_EQUATION(report);

    IS_ERR_OK(Differentiate(ctx, result));

    WriteTexTitle(report, "А теперь простенькое предложение: упростим это выражение.");

    IS_ERR_OK(OptimizeExpression(result, ctx));

    WriteTexTitle(report, "Выражение после упрощения:");

    BEGIN_EQUATION(report);
    BEGIN_BOXED_EQUATION(report);
    WriteTexFormula(report, result->ficPointer->left, ctx->table);
    END_BOXED_EQUATION(report);
    END_EQUATION(report);

    WriteTexTitle(report, "Господин Тейлор");
    WRITE_TEX_MESSAGE(report, "Разложим исходное выражение по формуле Тейлора в окрестности точки $x = 0$");

    // FIXME: hardcode
    binTree tailor_tree = {};
    TreeCtor(&tailor_tree);
    IS_ERR_OK(GetTailorExpression(ctx, 5, &tailor_tree));

    BEGIN_BOXED_EQUATION(report);
    WriteTexFormula(report, tailor_tree.ficPointer->left, ctx->table);
    END_BOXED_EQUATION(report);

    return ERR_OK;
}

err_t Differentiate(const DiffContext * ctx, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);

    HTML_MESSAGE(ctx->logStream, "Source expression:");
    DIF_LOGGING(ctx->logStream, ctx->sourceRoot, ctx->table);

    treeNode_t * newDerivative = TakeDerivative(ctx->sourceRoot, ctx);
    if (!newDerivative) return ERR_DERIVATIVE;

    if (AttachLeft(result->ficPointer, newDerivative) != ERR_OK)
        return ERR_ATTACH;

    IS_ERR_OK(TreeVerify(result));

    return ERR_OK;
}


err_t GetTailorExpression(const DiffContext * ctx, size_t order, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(!result->ficPointer->left);

    const constValue_t tailor_value = 0;
    varTable_t table = {};
    varId_t var_id   = 0;

    IS_ERR_OK(CreateVarTable(&table));

    TailorContext tailor_ctx = {};
    IS_ERR_OK(TailorContextCtor(ctx, &tailor_ctx, &table));
    
    treeNode_t * curr_parent     = result->ficPointer;
    treeNode_t * curr_expression = CopySubTree(ctx->sourceRoot);

    const treeElem_t add_oper = MakeOperValue(OP_ADD);
    IS_ERR_OK(AttachLeft(curr_parent, CreateNode(NODE_OP, add_oper)));
    constValue_t start_value = 0;
    IS_ERR_OK(ComputeNode(&table, ctx->sourceRoot, &start_value));
    treeNode_t * const_node = CreateNode(NODE_CONST, MakeConstValue(start_value));
    if (!const_node) return ERR_TAILOR;
    IS_ERR_OK(AttachLeft(curr_parent->left, const_node));

    // binTree tmp_tree = {};
    // TreeCtor(&tmp_tree);

    curr_parent = curr_parent->left;

    for (size_t i = 0; i < order; i++) {

        tailor_ctx.count = i + 1;
        treeNode_t * newDerivative = TakeDerivative(curr_expression, ctx);
        if (!newDerivative) return ERR_TAILOR;
        tailor_ctx.derivative = newDerivative;
        
        treeNode_t * member = CreateTailorMember(&tailor_ctx, ctx);
        if (!member) {
            TailorContextDtor(&tailor_ctx);
            // DeleteSubTree(curr_expression);
            return ERR_TAILOR_MEMBER;
        }
        IS_ERR_OK(AttachTailorMember(curr_parent, member));
        
        // IS_ERR_OK(OptimizeExpression(result, ctx));
        curr_expression = newDerivative;
    }
    
    IS_ERR_OK(OptimizeExpression(result, ctx));
    
    return ERR_OK;
}

err_t TailorContextCtor( const DiffContext * diff_ctx, 
                         TailorContext * tailor_ctx, 
                         varTable_t * tailor_table ) {

    ASSERT(diff_ctx);
    ASSERT(tailor_ctx);
    ASSERT(tailor_table);
    ASSERT(diff_ctx->table);
    ASSERT(diff_ctx->table->variables);

    varId_t diff_id = diff_ctx->diffId;
    ASSERT(IsIdPossible(diff_id, diff_ctx->table));

    const constValue_t tailor_value = 0;
    varId_t var_id = 0;

    IS_ERR_OK(RegisterVariable(tailor_table, diff_ctx->table->variables[diff_id].name, &var_id));
    IS_ERR_OK(SetVarValue(var_id, tailor_table, tailor_value));

    tailor_ctx->count = 0;
    tailor_ctx->table = tailor_table;
    tailor_ctx->derivative = NULL;

    return ERR_OK;
}

err_t TailorContextDtor(TailorContext * tailor_ctx) {

    ASSERT(tailor_ctx);

    err_t deleteStat = ERR_OK;
    if (tailor_ctx->derivative)
        deleteStat = DeleteSubTree(tailor_ctx->derivative);

    DestroyVarTable(tailor_ctx->table);
    *tailor_ctx = {};

    return deleteStat;
}

// ---------------------------------------------------------------
//  Optimization
// ---------------------------------------------------------------

err_t OptimizeExpression(binTree * tree, const DiffContext * ctx) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(TreeVerify(tree));
    ASSERT(ctx);
    FILE * report = ctx->reportStream;

    constValue_t result = 0;
    OptimizationContext optimization = {tree, ctx, 0, false};

    do {
        optimization.is_tree_changed = false;
        FoldConstant(tree->ficPointer->left, &result, &optimization);
        ConstElimination(tree->ficPointer->left, &result, &optimization);
    } while (optimization.is_tree_changed);

    #ifdef FUN_REPORT
    if (optimization.step != 0) END_ENUMERATE(report);
    #endif

    WRITE_TEX_MESSAGE(report, "Готово! Число упрощений: %zu.", optimization.step);

    IS_ERR_OK(TreeVerify(tree));
    HTML_MESSAGE(ctx->logStream, "Expression after optimization:");
    DIF_LOGGING(ctx->logStream, tree->ficPointer->left, ctx->table);

    return ERR_OK;
}

static void WriteOptimizationStep(OptimizationContext * report, const char * message) {

    #ifdef FUN_REPORT
    FILE * stream = report->ctx->reportStream;
    if (report->step == 0)
        BEGIN_ENUMERATE(stream);

    ITEM(stream);
    fprintf(stream, "%s\n", message);
    BEGIN_EQUATION(stream);
    WriteTexFormula(stream, report->tree->ficPointer->left, report->ctx->table);
    END_EQUATION(stream);
    #else
    (void)0;
    #endif

    report->step++;
    report->is_tree_changed = true;
}

static err_t FoldConstant(treeNode_t * node, constValue_t * result, OptimizationContext * report) {

    ASSERT(node);
    ASSERT(result);
    IS_ERR_OK(NodeVerify(node));

    treeNode_t * left   = node->left;
    treeNode_t * right  = node->right;
    treeNode_t * parent = node->parent;

    if (node->type == NODE_CONST) {
        *result = node->value.constVal;
        return ERR_OK;
    }
    if (node->type == NODE_VAR) return ERR_FOLD;

    if (node->type == NODE_OP) {

        const Operation * oper = GetOperationInfo(node->value.opVal);
        if (!oper || !oper->operation)                      return ERR_GET_OP;
        if (!left || (oper->nArgs == 2) != (right != NULL)) return ERR_CHILDS;

        constValue_t leftResult = 0;
        err_t leftStat = FoldConstant(node->left, &leftResult, report);

        constValue_t rightResult = 0;
        
        err_t rightStat = ERR_OK;
        if (right != NULL)
            rightStat = FoldConstant(node->right, &rightResult, report);

        if (leftStat != ERR_OK || rightStat != ERR_OK) return ERR_FOLD;
        if (node->value.opVal == OP_DIV) return ERR_FOLD;

        IS_ERR_OK(oper->operation(leftResult, rightResult, result));
        
        treeNode_t * newNode = CreateNode(NODE_CONST, MakeConstValue(*result));
        if (!newNode) return ERR_FOLD;

        const bool was_left = parent->left == node;
        IS_ERR_OK(UnlinkSubTree(node));
        IS_ERR_OK(DeleteSubTree(node));

        err_t attachStat = was_left ? AttachLeft(parent, newNode) :
                                      AttachRight(parent, newNode);
        IS_ERR_OK(attachStat);
        WriteOptimizationStep(report, "Свёртка констант.");
        return ERR_OK;
    }

    return ERR_FOLD;
}

static err_t ConstElimination(treeNode_t * node, constValue_t * result, OptimizationContext * report) {

    ASSERT(node);
    ASSERT(result);
    ASSERT(report);

    NODE_TYPES type     = node->type;

    if (type == NODE_CONST) {
        *result = node->value.constVal;
        return ERR_OK;
    }

    if (type == NODE_VAR) return ERR_FOLD;

    if (type == NODE_OP) {

        if (!node->left) return ERR_CHILDS;
        constValue_t left_result = -1;
        err_t leftStat = ConstElimination(node->left, &left_result, report);

        if (!node->right) return ERR_FOLD;
        constValue_t right_result = -1;
        err_t rightStat = ConstElimination(node->right, &right_result, report);

        if (rightStat != ERR_OK && leftStat != ERR_OK) return ERR_FOLD;
        if (!(left_result == 1 || left_result == 0) && 
            !(right_result == 1 || right_result == 0)) return ERR_FOLD;

        if (leftStat == ERR_OK) {
            if (left_result == 1)
                return EliminateOneConst(node, node->left, node->right, report);
            if (left_result == 0)
                return EliminateZeroConst(node, node->left, node->right, report);
        }

        if (rightStat == ERR_OK) {
            if (right_result == 1)
                return EliminateOneConst(node, node->right, node->left, report);
            if (right_result == 0)
                return EliminateZeroConst(node, node->right, node->left, report);
        }

    }

    return ERR_FOLD;
}

static err_t EliminateOneConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                               OptimizationContext * report) {

    ASSERT(elim_child);
    ASSERT(alive_child);
    ASSERT(node);
    ASSERT(node->parent);
    ASSERT(report);
    ASSERT((elim_child->type == NODE_CONST && elim_child->value.constVal == 1));
    if (elim_child != node->left && elim_child != node->right) return ERR_FOLD;
    if (alive_child != node->left && alive_child != node->right) return ERR_FOLD;

    const Operation * oper = GetOperationInfo(node->value.opVal);
    if (!oper) return ERR_FOLD;

    err_t elimStat = ERR_FOLD;
    switch (node->value.opVal) {
        case (OP_MUL):
            elimStat = EliminateOneMul(node, alive_child);
            break;
        case (OP_DIV):
            elimStat = EliminateOneDiv(node);
            break;
        case (OP_DEG):
            elimStat = EliminateOneDeg(node);
            break;
        default:
            return ERR_FOLD;
    }

    if (elimStat == ERR_FOLD) return ERR_FOLD;
    IS_ERR_OK(elimStat);
    WriteOptimizationStep(report, "Упрощение с единицей.");
    return ERR_OK;
}

static err_t EliminateZeroConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                                OptimizationContext * report) {

    ASSERT(elim_child);
    ASSERT(alive_child);
    ASSERT(node);
    ASSERT(node->parent);
    ASSERT(report);
    ASSERT((elim_child->type == NODE_CONST && elim_child->value.constVal == 0));
    if (elim_child != node->left && elim_child != node->right) return ERR_FOLD;
    if (alive_child != node->left && alive_child != node->right) return ERR_FOLD;

    const Operation * oper = GetOperationInfo(node->value.opVal);
    if (!oper) return ERR_FOLD;

    err_t elimStat = ERR_FOLD;
    switch (node->value.opVal) {
        case (OP_ADD):
            elimStat = EliminateZeroAdd(node, alive_child);
            break;
        case (OP_SUB):
            elimStat = EliminateZeroSub(node, alive_child);
            break;
        case (OP_MUL):
            elimStat = ReplaceWithZero(node, elim_child);
            break;
        case (OP_DIV):
            if (elim_child != node->left || alive_child->type != NODE_CONST ||
                alive_child->value.constVal == 0 || !isfinite(alive_child->value.constVal))
                return ERR_FOLD;
            elimStat = ReplaceWithZero(node, elim_child);
            break;
        case (OP_DEG):
            elimStat = EliminateZeroDeg(node, elim_child);
            break;
        default:
            return ERR_FOLD;
    }

    if (elimStat == ERR_FOLD) return ERR_FOLD;
    IS_ERR_OK(elimStat);
    WriteOptimizationStep(report, "Упрощение с нулём.");
    return ERR_OK;
}

static err_t EliminateZeroAdd(treeNode_t * node, treeNode_t * alive_child) {

    ASSERT(node);
    ASSERT(alive_child);
    ASSERT(node->parent);

    treeNode_t * parent = node->parent;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(alive_child));
    err_t attachStat = was_left ? AttachLeft(parent, alive_child) : AttachRight(parent, alive_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t EliminateZeroSub(treeNode_t * node, treeNode_t * alive_child) {

    ASSERT(node);
    ASSERT(alive_child);
    ASSERT(node->parent);

    if (alive_child != node->left) return ERR_FOLD;

    treeNode_t * parent = node->parent;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(alive_child));
    err_t attachStat = was_left ? AttachLeft(parent, alive_child) :
                                  AttachRight(parent, alive_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t ReplaceWithZero(treeNode_t * node, treeNode_t * elim_child) {

    ASSERT(node);
    ASSERT(elim_child);
    ASSERT(node->parent);

    treeNode_t * parent = node->parent;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(elim_child));
    err_t attachStat = was_left ? AttachLeft(parent, elim_child) :
                                  AttachRight(parent, elim_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t EliminateZeroDeg(treeNode_t * node, treeNode_t * elim_child) {

    ASSERT(node);
    ASSERT(elim_child);
    ASSERT(node->parent);

    if (elim_child != node->right) return ERR_FOLD;

    treeNode_t * parent = node->parent;
    const bool was_left = parent->left == node;

    elim_child->value.constVal = 1;
    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(elim_child));
    err_t attachStat = was_left ? AttachLeft(parent, elim_child) :
                                  AttachRight(parent, elim_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t EliminateOneMul(treeNode_t * node, treeNode_t * alive_child) {

    ASSERT(node);
    ASSERT(alive_child);
    ASSERT(node->parent);

    treeNode_t * parent = node->parent;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(alive_child));
    err_t attachStat = was_left ? AttachLeft(parent, alive_child) :
                                  AttachRight(parent, alive_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t EliminateOneDiv(treeNode_t * node) {

    ASSERT(node);
    ASSERT(node->parent);
    ASSERT(node->left);
    ASSERT(node->right);

    if (node->right->type != NODE_CONST || node->right->value.constVal != 1) return ERR_FOLD;

    treeNode_t * parent = node->parent;
    treeNode_t * alive_child = node->left;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(alive_child));
    err_t attachStat = was_left ? AttachLeft(parent, alive_child) : AttachRight(parent, alive_child);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

static err_t EliminateOneDeg(treeNode_t * node) {

    ASSERT(node);
    ASSERT(node->parent);
    ASSERT(node->left);

    treeNode_t * parent = node->parent;
    treeNode_t * left   = node->left;
    const bool was_left = parent->left == node;

    IS_ERR_OK(UnlinkSubTree(node));
    IS_ERR_OK(UnlinkSubTree(left));
    err_t attachStat = was_left ? AttachLeft(parent, left) :
                                  AttachRight(parent, left);
    IS_ERR_OK(attachStat);
    IS_ERR_OK(DeleteSubTree(node));

    return ERR_OK;
}

// ---------------------------------------------------------------
//  DSL (Domain specific language)
// ---------------------------------------------------------------

#define N_LEFT  ((node->left))
#define N_RIGHT ((node->right))

#define DIF_DL (TakeDerivative(N_LEFT,  ctx))
#define DIF_DR (TakeDerivative(N_RIGHT, ctx))

#define COPY_DL (CopySubTree(N_LEFT))
#define COPY_DR (CopySubTree(N_RIGHT))

#define DO_MUL(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_MUL), left, right, ctx))
#define DO_DIV(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_DIV), left, right, ctx))
#define DO_SUB(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_SUB), left, right, ctx))
#define DO_ADD(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_ADD), left, right, ctx))
#define DO_DEG(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_DEG), left, right, ctx))
#define DO_LN(left)         (MakeDifNode(NODE_OP, MakeOperValue(OP_LN),  left, NULL,  ctx))
#define DO_SIN(left)        (MakeDifNode(NODE_OP, MakeOperValue(OP_SIN), left, NULL,  ctx))
#define DO_COS(left)        (MakeDifNode(NODE_OP, MakeOperValue(OP_COS), left, NULL,  ctx))

#define DIF_CONST(val)  (MakeDifNode(NODE_CONST, MakeConstValue(val), NULL, NULL, ctx))
#define DIF_VAR(node)   (DIF_CONST(((node->value.varVal == ctx->diffId) ? 1 : 0)))

#define DIF_ADD()       (MakeDifNode(NODE_OP,    MakeOperValue(OP_ADD), DIF_DL, DIF_DR, ctx))
#define DIF_SUB()       (MakeDifNode(NODE_OP,    MakeOperValue(OP_SUB), DIF_DL, DIF_DR, ctx))

#define DIF_MUL() (MakeDifNode( NODE_OP, MakeOperValue(OP_ADD), \
                                DO_MUL(DIF_DL, COPY_DR), DO_MUL(COPY_DL, DIF_DR), ctx ))

#define DIF_DIV() (DO_DIV (                                                    \
                    DO_SUB( DO_MUL(DIF_DL, COPY_DR), DO_MUL(COPY_DL, DIF_DR) ),\
                    DO_MUL( COPY_DR, COPY_DR )                                 \
                  )                                                            \
                )

// ------------------------------------------------------------------
//   Differentiate functions
// ------------------------------------------------------------------

static err_t Factorial(size_t n, constValue_t * result) {

    ASSERT(result);

    if (n <= 1) {
        *result = 1;
        return ERR_OK;
    }

    err_t status = Factorial(n - 1, result);
    IS_ERR_OK(status);
    *result *= n;
    return ERR_OK;
}

treeNode_t * CreateTailorMember(TailorContext * tailor_ctx,
                                const DiffContext * ctx) {

    ASSERT(tailor_ctx);
    ASSERT(ctx);

    constValue_t coeff_value = 0;
    if (ComputeNode(tailor_ctx->table, tailor_ctx->derivative, &coeff_value) != ERR_OK)
        return NULL;

    constValue_t factorial = 0;
    if (Factorial(tailor_ctx->count, &factorial) != ERR_OK)
        return NULL;
    
    treeNode_t * coeff    =  CreateNode(NODE_CONST, MakeConstValue(coeff_value));
    treeNode_t * var_node =  CreateNode(NODE_VAR,   MakeVariableValue(ctx->diffId));
    treeNode_t * deg_value = CreateNode(NODE_CONST, MakeConstValue(tailor_ctx->count));
    treeNode_t * divisor   = CreateNode(NODE_CONST, MakeConstValue(factorial));

    if (!coeff || !var_node || !deg_value || !divisor) {
        free(coeff);
        free(var_node);
        free(deg_value);
        free(divisor);
        return NULL;
    }
    
    return DO_MUL(
        DO_DIV(coeff, divisor),
        DO_DEG(var_node, deg_value)
    );
}

err_t AttachTailorMember(treeNode_t * parent, treeNode_t * member) {

    ASSERT(parent);
    ASSERT(member);

    treeNode_t * old_child = parent->right;

    if (!old_child) return AttachRight(parent, member);
    UnlinkSubTree(old_child);

    const treeElem_t add_oper = MakeOperValue(OP_ADD);
    treeNode_t * new_oper     = CreateNode(NODE_OP, add_oper);

    IS_ERR_OK(AttachRight(parent, new_oper));
    IS_ERR_OK(AttachLeft(new_oper, old_child));
    IS_ERR_OK(AttachRight(new_oper, member));

    return ERR_OK;
}

treeNode_t * DiffAdd(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_ADD(diffLeft, diffRight);
}

treeNode_t * DiffSub(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_SUB(diffLeft, diffRight);
}

treeNode_t * DiffMul(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_ADD( DO_MUL(diffLeft, COPY_DR),
                   DO_MUL(COPY_DL, diffRight) );
}

treeNode_t * DiffDiv(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    if (node->type == NODE_CONST && node->value.constVal == 0) {
        // expression->error = ERR_DIV_NULL;
        return NULL; // TODO: delete return from here
    }

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return (DO_DIV (                                                 
                DO_SUB( DO_MUL(diffLeft, COPY_DR), DO_MUL(COPY_DL, diffRight) ),
                DO_DEG( COPY_DR, DIF_CONST(2))                                 
                )                                                            
            );
}

treeNode_t * DiffLn(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_DIV(diffLeft, COPY_DL);
}

treeNode_t * DiffSin(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_MUL( DO_COS(COPY_DL), diffLeft );
}

treeNode_t * DiffCos(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_MUL( DO_MUL(DIF_CONST(-1), DO_SIN(COPY_DL)), diffLeft );
}

treeNode_t * DiffTg(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_DIV( diffLeft, DO_DEG(DO_COS(COPY_DL), DIF_CONST(2)) );
}

treeNode_t * DiffCtg(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_DIV( DO_MUL(DIF_CONST(-1), diffLeft), DO_DEG(DO_SIN(COPY_DL), DIF_CONST(2)) );
}

treeNode_t * DiffArcSin(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;
    treeNode_t * denominator = DO_DEG( DO_SUB(DIF_CONST(1), DO_DEG(COPY_DL, DIF_CONST(2))),
                                       DIF_CONST(0.5) );

    return DO_DIV(diffLeft, denominator);
}

treeNode_t * DiffArcCos(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;
    treeNode_t * denominator = DO_DEG( DO_SUB(DIF_CONST(1), DO_DEG(COPY_DL, DIF_CONST(2))),
                                       DIF_CONST(0.5) );

    return DO_DIV( DO_MUL(DIF_CONST(-1), diffLeft), denominator );
}

treeNode_t * DiffArcTg(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    treeNode_t * diffLeft = DIF_DL;

    return DO_DIV( diffLeft, DO_ADD(DIF_CONST(1), DO_DEG(COPY_DL, DIF_CONST(2))) );
}

static bool DependsOnVar(const treeNode_t * node, varId_t diffId) {

    if (!node) return false;
    if (node->type == NODE_VAR) return node->value.varVal == diffId;
    if (node->type != NODE_OP)  return false;

    return DependsOnVar(node->left, diffId) || DependsOnVar(node->right, diffId);
}

static treeNode_t * DiffConstOperExponent(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);

    treeNode_t * diffRight = DIF_DR;

    return DO_MUL( DO_MUL(DO_DEG(COPY_DL, COPY_DR), DO_LN(COPY_DL)), diffRight );
}

static treeNode_t * DiffOperConstExponent(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);

    treeNode_t * diffLeft = DIF_DL;
    if (N_RIGHT->type == NODE_CONST && N_RIGHT->value.constVal == 1) return diffLeft;

    return DO_MUL( DO_MUL(COPY_DR, DO_DEG(COPY_DL, DO_SUB(COPY_DR, DIF_CONST(1)))), diffLeft );
}

static treeNode_t * DiffOperOperExponent(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_MUL( DO_DEG(COPY_DL, COPY_DR),
                   DO_ADD( DO_MUL(diffRight, DO_LN(COPY_DL)),
                           DO_MUL(COPY_DR, DO_DIV(diffLeft, COPY_DL)) ) );
}

static treeNode_t * DiffConstVarExponent(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);

    return DO_MUL( DO_DEG(COPY_DL, COPY_DR), DO_LN(COPY_DL) );
}

static treeNode_t * DiffVarConstExponent(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);

    return DO_MUL( COPY_DR, DO_DEG(COPY_DL, DO_SUB(COPY_DR, DIF_CONST(1))) );
}

static treeNode_t * DiffVarVarExponent(const treeNode_t * node, const DiffContext * ctx) {

    if (N_RIGHT->value.varVal != ctx->diffId) return DiffVarConstExponent(node, ctx);
    if (N_LEFT->value.varVal  != ctx->diffId) return DiffConstVarExponent(node, ctx);

    return DO_MUL( DO_DEG(COPY_DL, COPY_DR), DO_ADD(DO_LN(COPY_DL), DIF_CONST(1)) );
}

static treeNode_t * DiffVarOperExponent(const treeNode_t * node, const DiffContext * ctx) {

    if (N_LEFT->value.varVal != ctx->diffId) return DiffConstOperExponent(node, ctx);
    if (!DependsOnVar(N_RIGHT, ctx->diffId)) return DiffVarConstExponent(node, ctx);

    treeNode_t * diffRight = DIF_DR;

    return DO_MUL( DO_DEG(COPY_DL, COPY_DR),
                   DO_ADD( DO_MUL(diffRight, DO_LN(COPY_DL)), DO_DIV(COPY_DR, COPY_DL) ) );
}

static treeNode_t * DiffOperVarExponent(const treeNode_t * node, const DiffContext * ctx) {

    if (N_RIGHT->value.varVal != ctx->diffId) return DiffOperConstExponent(node, ctx);
    if (!DependsOnVar(N_LEFT, ctx->diffId))   return DiffConstVarExponent(node, ctx);

    treeNode_t * diffLeft = DIF_DL;

    return DO_MUL( DO_DEG(COPY_DL, COPY_DR),
                   DO_ADD( DO_LN(COPY_DL), DO_MUL(COPY_DR, DO_DIV(diffLeft, COPY_DL)) ) );
}

treeNode_t * DiffDeg(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(node->left);
    ASSERT(node->right);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    NODE_TYPES left_type  = node->left->type;
    NODE_TYPES right_type = node->right->type;

    if (left_type == NODE_CONST && right_type == NODE_CONST)
        return DIF_CONST(0);

    if (left_type == NODE_CONST && right_type == NODE_VAR)
        return DiffConstVarExponent(node, ctx);

    if (left_type == NODE_CONST && right_type == NODE_OP)
        return DiffConstOperExponent(node, ctx);

    if (left_type == NODE_VAR && right_type == NODE_CONST)
        return DiffVarConstExponent(node, ctx);

    if (left_type == NODE_VAR && right_type == NODE_VAR)
        return DiffVarVarExponent(node, ctx);

    if (left_type == NODE_VAR && right_type == NODE_OP)
        return DiffVarOperExponent(node, ctx);

    if (left_type == NODE_OP && right_type == NODE_CONST)
        return DiffOperConstExponent(node, ctx);

    if (left_type == NODE_OP && right_type == NODE_VAR)
        return DiffOperVarExponent(node, ctx);

    if (left_type == NODE_OP && right_type == NODE_OP)
        return DiffOperOperExponent(node, ctx);

    return NULL;
}

//!  Main function for getting a derivative of some math function
// TODO: TakeDerivative(treeNode_t * node, const DiffContext * ctx);
struct treeNode_t * TakeDerivative(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId, ctx->table));

    BeginReportStep(ctx->reportStream, node, ctx->table);

    treeNode_t * derivative = NULL;

    switch (node->type) {
    
        case (NODE_CONST): derivative = DIF_CONST(0);  break;

        case (NODE_VAR):   derivative = DIF_VAR(node); break;

        case (NODE_OP): {

            const Operation * operInfo = GetOperationInfo(node->value.opVal);
            if (!operInfo || !operInfo->differentiate) break;

            treeNode_t * newDerivative = operInfo->differentiate(node, ctx);
            // if (ctx->error != ERR_OK) printf("Error description");

            derivative = newDerivative;

            break; 
        }

        default: break;
    }

    if (!derivative) return NULL;

    EndReportStep(ctx->reportStream, node, derivative, ctx->table);

    return derivative;
}

err_t ComputeNode(const varTable_t * table,
                  const treeNode_t * node,
                  constValue_t * result) {

    ASSERT(node);
    ASSERT(result);

    err_t verifyStat = NodeVerify(node);
    IS_ERR_OK(verifyStat);

    treeNode_t * left  = node->left;
    treeNode_t * right = node->right;

    if (node->type == NODE_CONST) {
        *result = node->value.constVal;
        return ERR_OK;
    }

    if (node->type == NODE_VAR) {
        return GetVarValue(node->value.varVal, table, result);
    }

    if (node->type == NODE_OP) {

        const Operation * oper = GetOperationInfo(node->value.opVal);
        if (!oper || !oper->operation) return ERR_GET_OP;
        if (!left || (oper->nArgs == 2) != (right != NULL)) return ERR_CHILDS;

        constValue_t leftResult = 0;
        err_t leftStat = ComputeNode(table, left, &leftResult);
        IS_ERR_OK(leftStat);

        constValue_t rightResult = 0;
        if (right) {
            err_t rightStat = ComputeNode(table, right, &rightResult);
            IS_ERR_OK(rightStat);
        }

        return oper->operation(leftResult, rightResult, result);
    }

    return ERR_COMPUTE;
}

static err_t ParseTangentPoint(const char * argument, CmdArguments * args) {

    char * end = NULL;
    errno = 0;
    constValue_t value = strtod(argument, &end);
    if (*end != '\0' || !isfinite(value))
        return ERR_INPUT;

    args->drawTangent  = true;
    args->tangentPoint = value;
    return ERR_OK;
}

err_t ArgvParser(int argc, char * argv[], CmdArguments * args) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(args);

    struct option longOptions[] = {
        {"database", required_argument, 0, 'd'},
        {"output",   required_argument, 0, 'o'},
        {"diffvar",  required_argument, 0, 'v'},
        {"graph",    no_argument,       0, 'g'},
        {"tang",     required_argument, 0, 't'},
        {0, 0, 0, 0}
    };

    int flag = 0;
    int optIndex = 0;

    while ((flag = getopt_long(argc, argv, "d:o:v:", longOptions, &optIndex)) != -1) {
        switch (flag) {
            case ('d'): args->database   = optarg; break;
            case ('o'): args->reportFile = optarg; break;
            case ('v'): args->diffName   = optarg; break;
            case ('g'): args->drawGraph  = true;   break;
            case ('t'): {
                IS_ERR_OK(ParseTangentPoint(optarg, args));
                break;
            }
            default: return ERR_INPUT;
        }
    }

    if (optind != argc || !args->database || !*args->database) return ERR_INPUT;

    return ERR_OK;
}

static treeElem_t MakeConstValue(constValue_t value) {
    
    treeElem_t newValue = {};
    newValue.constVal = value;
    return newValue;
}

static treeElem_t MakeVariableValue(varId_t value) {

    treeElem_t newValue = {};
    newValue.varVal = value;
    return newValue;
}

static treeElem_t MakeOperValue(operValue_t value) {

    treeElem_t newValue = {};
    newValue.opVal = value;
    return newValue;
}

static struct treeNode_t * MakeDifNode( enum NODE_TYPES type,
                                        treeElem_t value,
                                        treeNode_t * left,
                                        treeNode_t * right,
                                        const DiffContext * ctx ) {

    ASSERT(ctx);

    treeNode_t * newNode = CreateNode(type, value);
    if (!newNode) return NULL;
        
    newNode->left   = left;
    newNode->right  = right;
    newNode->parent = NULL;
        
    if (left)  left->parent  = newNode;
    if (right) right->parent = newNode;

    return newNode;
}

static struct treeNode_t * CopySubTree(const treeNode_t * node) {

    ASSERT(node);

    if (NodeVerify(node) != ERR_OK) {
        PRINT_DEBUG("Current node %p doesn't verified\n", node);
        return NULL;
    }

    treeNode_t * newRoot = CreateNode(node->type, node->value);
    if (!newRoot) return NULL;

    if (node->left)  {
        treeNode_t * newLeft = CopySubTree(node->left);
        if (!newLeft) {
            free(newRoot);
            return NULL;
        }
        if (AttachLeft(newRoot, newLeft) != ERR_OK) return NULL;
    }

    if (node->right) {
        treeNode_t * newRight = CopySubTree(node->right);
        if (!newRight) {
            free(newRoot);
            return NULL;
        }
        if (AttachRight(newRoot, newRight) != ERR_OK) return NULL;
    }

    return newRoot;
}
