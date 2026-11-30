#include "../include/diff.h"
#include "../include/report.h"
#include "../include/log.h"
#include "../include/variables.h"

// TODO: how to collect constants like e, pi and etc

static treeElem_t MakeConstValue(constValue_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeOperValue(operValue_t value);

static struct treeNode_t * CopySubTree(treeNode_t * node);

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

static void WriteOptimizationStep(OptimizationContext * report, const char * message);
static err_t FoldConstant(treeNode_t * node, constValue_t * result, OptimizationContext * report);
static err_t ConstElimination(treeNode_t * node, constValue_t * result, OptimizationContext * report);
static err_t EliminateOneConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                               OptimizationContext * report);
static err_t EliminateZeroConst(treeNode_t * node, treeNode_t * elim_child, treeNode_t * alive_child,
                                OptimizationContext * report);

static err_t EliminateZeroAdd(treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateZeroSub(treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateZeroMul(treeNode_t * node, treeNode_t * elim_child);
static err_t EliminateZeroDeg(treeNode_t * node, treeNode_t * elim_child);
static err_t EliminateOneMul (treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateOneDiv (treeNode_t * node, treeNode_t * alive_child);
static err_t EliminateOneDeg (treeNode_t * node);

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

    if (args->drawGraph) {
        // _mkdir("cache");
        // FILE * tmp_file_formula = fopen(tmp_filename, "w");
        // if (!tmp_file_formula) {
        //     fclose(ctx->logStream);
        //     return ERR_CTOR;
        // }
        // ctx->file_formula = tmp_file_formula;
        ctx->drawGraph = true;
    }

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

    ctx->diffId     = diffId;
    ctx->drawGraph  = args->drawGraph;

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

    return ERR_OK;
}

err_t Differentiate(DiffContext * ctx, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);

    treeNode_t * newDerivative = TakeDerivative(ctx->sourceRoot, ctx);
    if (!newDerivative) return ERR_DERIVATIVE;

    if (AttachLeft(result->ficPointer, newDerivative) != ERR_OK)
        return ERR_ATTACH;

    IS_ERR_OK(TreeVerify(result));

    // OptimizeExpression(result);

    return ERR_OK;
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
    treeNode_t * dif_root = tree->ficPointer->left;

    constValue_t result = 0;
    OptimizationContext optimization = {tree, ctx, 0, false};

    do {
        optimization.is_tree_changed = false;
        FoldConstant(dif_root, &result, &optimization);
        ConstElimination(dif_root, &result, &optimization);
    } while (optimization.is_tree_changed);

    #ifdef FUN_REPORT
    if (optimization.step != 0) END_ENUMERATE(report);
    #endif

    WRITE_TEX_MESSAGE(report, "Готово! Число упрощений: %zu.", optimization.step);

    return TreeVerify(tree);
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
            elimStat = EliminateOneDiv(node, alive_child);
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
            elimStat = EliminateZeroMul(node, elim_child);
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

static err_t EliminateZeroMul(treeNode_t * node, treeNode_t * elim_child) {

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

static err_t EliminateOneDiv(treeNode_t * node, treeNode_t * alive_child) {

    ASSERT(node);
    ASSERT(alive_child);
    ASSERT(node->parent);

    if (alive_child != node->left) return ERR_FOLD;

    treeNode_t * parent = node->parent;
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

    HTML_MESSAGE(ctx->logStream, "The current subtree for differentiation:");
    DIF_LOGGING(ctx->logStream, node, ctx->table);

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

err_t ArgvParser(int argc, char * argv[], CmdArguments * args) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(args);

    struct option longOptions[] = {
        {"database", required_argument, 0, 'd'},
        {"output",   required_argument, 0, 'o'},
        {"diffvar",  required_argument, 0, 'v'},
        {"graph",    no_argument,       0, 'g'},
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

    HTML_MESSAGE(ctx->logStream, "The new differs node is:");
    DIF_LOGGING(ctx->logStream, newNode, ctx->table);
    
    return newNode;
}

static struct treeNode_t * CopySubTree(treeNode_t * node) {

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
