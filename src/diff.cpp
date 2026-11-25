#include "../include/diff.h"
#include "../include/report.h"
#include "../include/log.h"
#include "../include/variables.h"

// TODO: fix report writing
//          make a lot of functions with their printing rules

// TODO: how to collect constants like e, pi and etc

static treeElem_t MakeConstValue(constValue_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeOperValue(operValue_t value);

static err_t CalcOperationResult(enum NODE_OPER type, constValue_t leftResult,
                                 constValue_t rightResult, constValue_t * result);

static struct treeNode_t * CopySubTree(treeNode_t * node);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                       treeNode_t * left, treeNode_t * right,
                                       const DiffContext * ctx);


err_t DiffContextCtor(DiffContext * ctx, const binTree * tree,
                      const char * reportFile, varId_t diffId) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(ctx);
    ASSERT(IsIdPossible(diffId));

    err_t htmlStat = PrepareHTML(&ctx->logStream);
    IS_STAT_OK(htmlStat);

    err_t reportStat = ReportOpen(&ctx->reportStream,
                                 (reportFile == NULL) ?
                                    DEFAULT_OUTPUT : reportFile);
    IS_STAT_OK(reportStat);

    ctx->sourceRoot = tree->ficPointer->left;
    ctx->diffId     = diffId;

    return ERR_OK;
}

err_t DiffContextDtor(DiffContext * ctx) {

    fclose(ctx->logStream);
    fclose(ctx->reportStream);
    fclose(ctx->logStream);

    err_t closeStat = ReportClose(ctx->reportStream);
    IS_STAT_OK(closeStat);

    return ERR_OK;
}

err_t Differentiate(DiffContext * ctx) {

    ASSERT(ctx);

    /*
    ASSERT(database);
    // ReportFile may be NULL

    // TODO: TXLib nightmare
    // TODO: --deepseek, tokens, one time password, ограничить глубину поиска

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = LoadTree(database, &tree);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        return ERR_RESTORE;
    }

    err_t htmlStat = PrepareHTML(&logStream);
    if (htmlStat != ERR_OK) {
        TreeDtor(&tree);
        return htmlStat;
    }

    err_t reportStat = ReportOpen(&reportStream, 
                                 (reportFile == NULL) ? 
                                    DEFAULT_OUTPUT : reportFile);
    IS_STAT_OK(reportStat);

    binTree diffTree = {};
    err_t diffStat   = TreeCtor(&diffTree);
    IS_STAT_OK(diffStat); */

    treeNode_t * newDerivative = TakeDerivative(ctx->sourceRoot, ctx);
    if (!newDerivative) return ERR_DERIVATIVE;

    // TODO: what I should return?

    // IS_STAT_OK(AttachLeft(diffTree.ficPointer, newDerivative));

    
//
    // TreeDtor(&tree);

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
    ASSERT(IsIdPossible(ctx->diffId));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_ADD(diffLeft, diffRight);
}

treeNode_t * DiffSub(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_SUB(diffLeft, diffRight);
}

treeNode_t * DiffMul(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId));

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return DO_ADD( DO_MUL(diffLeft, COPY_DR),
                   DO_MUL(COPY_DL, diffRight) );
}

treeNode_t * DiffDiv(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId));

    if (node->type == NODE_CONST && node->value.constVal == 0) {
        // expression->error = ERR_DIV_NULL;
        return NULL; // TODO: delete return from here
    }

    treeNode_t * diffLeft  = DIF_DL;
    treeNode_t * diffRight = DIF_DR;

    return (DO_DIV (                                                 
                DO_SUB( DO_MUL(diffLeft, COPY_DR), DO_MUL(COPY_DL, diffRight) ),
                DO_MUL( COPY_DR, COPY_DR ) // TODO: degree ^ 2                                 
                )                                                            
            );
}

/*

struct DiffContext {

    varId_t      diffId;
    varTable_t * table;
    err_t        error;

    FILE * reportStream;
    FILE * logStream;
};

*/

//!  Main function for getting a derivative of some math function
// TODO: TakeDerivative(treeNode_t * node, const DiffContext * ctx);
struct treeNode_t * TakeDerivative(const treeNode_t * node, const DiffContext * ctx) {

    ASSERT(node);
    ASSERT(ctx);
    ASSERT(IsIdPossible(ctx->diffId));

    HTML_MESSAGE(ctx->logStream, "The current subtree for differentiation:");
    DIF_LOGGING(ctx->logStream, node);

    BeginReportStep(ctx->reportStream, node);

    treeNode_t * derivative = NULL;

    switch (node->type) {
    
        case (NODE_CONST): derivative = DIF_CONST(0);  break;

        case (NODE_VAR):   derivative = DIF_VAR(node); break;

        case (NODE_OP): {

            const OperationInfo * operInfo = GetOperationInfo(node->value.opVal);
            if (!operInfo || !operInfo->differentiate) break;

            treeNode_t * newDerivative = operInfo->differentiate(node, ctx);
            // if (expression->error != ERR_OK) printf("Error description");

            derivative = newDerivative;

            /*
            switch (node->value.opVal) {
            
                case (OP_ADD): derivative = DIF_ADD();  break;

                case (OP_SUB): derivative = DIF_SUB();  break;

                case (OP_MUL): derivative = DIF_MUL(); break;

                case (OP_DIV): derivative = DIF_DIV(); break;

                default: break;
            }
            */

            break; 
        }

        default: break;
    }

    if (!derivative) return NULL;

    // ReportStep(reportStream, node, derivative);
    EndReportStep(ctx->reportStream, node, derivative);

    return derivative;
}

err_t ComputeNode(const treeNode_t * node, constValue_t * result) {

    ASSERT(node);
    ASSERT(result);

    err_t verifyStat = NodeVerify(node);
    IS_STAT_OK(verifyStat);

    treeNode_t * left  = node->left;
    treeNode_t * right = node->right;

    if (node->type == NODE_CONST) {
        *result = node->value.constVal;
        return ERR_OK;
    }

    if (node->type == NODE_VAR) {
        return GetVarValue(node->value.varVal, result);
    }

    if (node->type == NODE_OP) {

        // if (node->left && node->right)
        constValue_t leftResult = 0;
        err_t leftStat = ComputeNode(left, &leftResult);
        IS_STAT_OK(leftStat);

        constValue_t rightResult = 0;
        err_t rightStat = ComputeNode(right, &rightResult);
        IS_STAT_OK(rightStat);

        constValue_t newResult = 0;
        err_t calcStat = CalcOperationResult(node->value.opVal, leftResult,
                                             rightResult, &newResult);
        IS_STAT_OK(calcStat);
        *result = newResult;

        return ERR_OK;
    }

    return ERR_COMPUTE;
}

static err_t CalcOperationResult(enum NODE_OPER type,
                                 constValue_t leftResult,
                                 constValue_t rightResult,
                                 constValue_t * result) {

    ASSERT(result);

    const OperationInfo * oper = GetOperationInfo(type);
    if (oper == NULL || oper->nArgs != 2 || oper->operation == NULL) 
        return ERR_GET_OP;

    constValue_t newResult = 0;
    err_t calcStat = oper->operation(leftResult, rightResult, &newResult);
    IS_STAT_OK(calcStat);

    *result = newResult;

    return ERR_OK;
}

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo,
                 varId_t * diffId) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(readFrom);
    ASSERT(writeTo);
    ASSERT(diffId);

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
            case ('v'): {
                err_t findStat = FindVarId(optarg, diffId);
                IS_STAT_OK(findStat);
                break;
            }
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
    DIF_LOGGING(ctx->logStream, newNode);
    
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
