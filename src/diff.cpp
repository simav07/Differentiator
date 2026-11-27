#include "../include/diff.h"
#include "../include/report.h"
#include "../include/log.h"
#include "../include/variables.h"

// TODO: how to collect constants like e, pi and etc

static treeElem_t MakeConstValue(constValue_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeOperValue(operValue_t value);

static struct treeNode_t * CopySubTree(treeNode_t * node);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                       treeNode_t * left, treeNode_t * right,
                                       const DiffContext * ctx);

static bool DependsOnVar(const treeNode_t * node, varId_t diffId);

static err_t FoldConstant(treeNode_t * node, constValue_t * result);


err_t DiffContextCtor(DiffContext * ctx, const binTree * tree,
                      const char * reportFile, varId_t diffId,
                      const varTable_t * table) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(ctx);
    if (!IsIdPossible(diffId, table)) return ERR_DIF_CTOR;

    err_t htmlStat = PrepareHTML(&ctx->logStream);
    IS_ERR_OK(htmlStat);

    err_t reportStat = ReportOpen(&ctx->reportStream,
                                 (reportFile == NULL) ?
                                    DEFAULT_OUTPUT : reportFile);
    if (reportStat != ERR_OK) {
        fclose(ctx->logStream);
        ctx->logStream = NULL;
        return reportStat;
    }

    ctx->sourceRoot = tree->ficPointer->left;
    ctx->table = table;

    ctx->diffId     = diffId;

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

    return logStat;
}

err_t Differentiate(DiffContext * ctx, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(result->ficPointer);

    WriteTexTitle(ctx->reportStream, "Вычислим легкую производную.");

    treeNode_t * newDerivative = TakeDerivative(ctx->sourceRoot, ctx);
    if (!newDerivative) return ERR_DERIVATIVE;

    if (AttachLeft(result->ficPointer, newDerivative) != ERR_OK)
        return ERR_ATTACH;

    IS_ERR_OK(TreeVerify(result));

    OptimizeExpression(result);

    WriteTexTitle(ctx->reportStream, "Выражение после упрощения:");

    fprintf(ctx->reportStream, "\\begin{equation*}\n\\adjustbox{max width=\\linewidth}{$\\displaystyle ");
    WriteTexFormula(ctx->reportStream, result->ficPointer->left, ctx->table);
    fprintf(ctx->reportStream, "$}\n\\end{equation*}\n");

    return ERR_OK;
}

// ---------------------------------------------------------------
//  Optimization
// ---------------------------------------------------------------

err_t OptimizeExpression(binTree * tree) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);
    IS_ERR_OK(TreeVerify(tree));

    treeNode_t * root = tree->ficPointer->left;

    bool treeChanged = false;

    constValue_t result = 0;
    size_t begin_leaves = CountLeaves(root);
    
    size_t curr_leaves = begin_leaves;

    do {

        FoldConstant(root, &result);
        curr_leaves = CountLeaves(root);
        treeChanged = (curr_leaves == begin_leaves) ? false : true;
        begin_leaves = curr_leaves;

    } while (treeChanged);

    return TreeVerify(tree);
}

static err_t FoldConstant(treeNode_t * node, constValue_t * result) {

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

        const OperationInfo * oper = GetOperationInfo(node->value.opVal);
        if (!oper || !oper->operation)                      return ERR_GET_OP;
        if (!left || (oper->nArgs == 2) != (right != NULL)) return ERR_CHILDS;

        constValue_t leftResult = 0;
        err_t leftStat = FoldConstant(node->left, &leftResult);

        constValue_t rightResult = 0;
        
        err_t rightStat = ERR_OK;
        if (right != NULL)
            rightStat = FoldConstant(node->right, &rightResult);

        if (leftStat != ERR_OK || rightStat != ERR_OK) return ERR_FOLD;

        IS_ERR_OK(oper->operation(leftResult, rightResult, result));
        
        treeNode_t * newNode = CreateNode(NODE_CONST, MakeConstValue(*result));
        if (!newNode) return ERR_FOLD;

        IS_ERR_OK(UnlinkSubTree(node));
        IS_ERR_OK(DeleteSubTree(node));

        if (!parent->left)  return AttachLeft(parent, newNode);
        if (!parent->right) return AttachRight(parent, newNode);
    }

    return ERR_FOLD;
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
    if (!DependsOnVar(N_LEFT, ctx->diffId))  return DiffConstVarExponent(node, ctx);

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

            const OperationInfo * operInfo = GetOperationInfo(node->value.opVal);
            if (!operInfo || !operInfo->differentiate) break;

            treeNode_t * newDerivative = operInfo->differentiate(node, ctx);
            // if (ctx->error != ERR_OK) printf("Error description");

            derivative = newDerivative;

            break; 
        }

        default: break;
    }

    if (!derivative) return NULL;

    // ReportStep(reportStream, node, derivative);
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

        const OperationInfo * oper = GetOperationInfo(node->value.opVal);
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

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo,
                 const char ** diffName) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(readFrom);
    ASSERT(writeTo);
    ASSERT(diffName);

    struct option longOptions[] = {
        {"database", required_argument, 0, 'd'},
        {"output",   required_argument, 0, 'o'},
        {"diffvar",  required_argument, 0, 'v'},
        {0, 0, 0, 0}
    };

    int flag = 0;
    int optIndex = 0;

    while ((flag = getopt_long(argc, argv, "d:o:v:", longOptions, &optIndex)) != -1) {
        switch (flag) {
            case ('d'): *readFrom = optarg; break;
            case ('o'): *writeTo  = optarg; break;
            case ('v'): *diffName = optarg; break;
            default: return ERR_INPUT;
        }
    }

    if (!*writeTo) *writeTo = NULL;
    if (optind != argc || !*readFrom || !**readFrom) return ERR_INPUT;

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
