#include "include/diff.h"
#include "include/report.h"
#include "include/log.h"

// TODO: logging
// TODO: function that includes loading diff tree, calculating, logging,
//       and printing result
// TODO: array with values of variables (for x for example)
// TODO: CopySubTree()

static FILE * reportStream = NULL;
static FILE * logStream    = NULL;

static treeElem_t MakeConstValue(constValue_t value);
// TODO: MakeVarValue()
static treeElem_t MakeOperValue(operValue_t value);

static err_t CalcOperationResult(enum NODE_OPER type, constValue_t leftResult,
                                 constValue_t rightResult, constValue_t * result);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                      treeNode_t * left, treeNode_t * right);

static void ReportStep(Report * report);

// ARCHITECTURE
/*
    1. Read the formula.
    Read buffer:
        a) enum NODE_TYPES GetOperatorType(const char * operInfo)
        b) err_t SetNodeData(const char * operBuffer, enum NODE_TYPES * type, treeElem_t * value)
            -> for every case - own parser (const, var, op)
            -> for every case: node->value = newValue;
    2. RestoreTree
    3. Prepare .tex
    3. TakeDerivative(tree->ficPointer->left);
        a) CopySubTree()
        b) ComputeNode()
    4. Functions for differentiator: degree, trigonometric functions, logarithm, exponent
*/

err_t StartDifferentiator(const char * database) {

    ASSERT(database);

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = RestoreTree(database, &tree);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        return ERR_RESTORE;
    }

    // FILE * htmlStream = NULL;
    err_t htmlStat = PrepareHTML(&logStream);
    if (htmlStat != ERR_OK) {
        // TreeDtor(&tree);
        // TreeDtor(&diffTree);
        return htmlStat;
    }

    binTree diffTree = {};
    err_t diffStat   = TreeCtor(&diffTree);
    IS_STAT_OK(diffStat);

    treeNode_t * newDerivative = TakeDerivative(tree.ficPointer->left);
    if (!newDerivative) return ERR_DERIVATIVE;
    IS_STAT_OK(AttachLeft(diffTree.ficPointer, newDerivative));
    
    constValue_t result = 0;
    IS_STAT_OK(ComputeNode(diffTree.ficPointer->left, &result));
    printf("Result: %lg\n", result);


    err_t dumpStat = TreeDump(logStream, tree.ficPointer);
    TreeDump(logStream, diffTree.ficPointer);
    if (dumpStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF TREE DUMP\n");
        fclose(logStream);
        TreeDtor(&tree);
        return dumpStat;
    }

    int closeStat = fclose(logStream);

    TreeDtor(&tree);
    if (closeStat != 0) return ERR_FILEWRITE;

    return ERR_OK;
}

    
// ---------------------------------------------------------------
//  DLS
// ---------------------------------------------------------------

#define DIF_DL (TakeDerivative(node->left))
#define DIF_DR (TakeDerivative(node->right))

#define DIF_CONST(val)        (MakeDifNode(NODE_CONST, MakeConstValue(val), NULL, NULL))
#define DIF_ADD(left, right)  (MakeDifNode(NODE_OP,    MakeOperValue(OP_ADD), left, right))

struct treeNode_t * TakeDerivative(const treeNode_t * node /*, Report * report*/) {

    ASSERT(node);

    HTML_MESSAGE(logStream, "The current subtree for differentiation:");
    DIF_LOGGING(logStream, node);
    // REPORT -> ReportStep(report);

    switch (node->type) {
    
        case (NODE_CONST): return DIF_CONST(0);
        case (NODE_VAR):   return DIF_CONST(1);

        case (NODE_OP): {
            switch (node->value.opVal) {
            
                case (OP_ADD): return DIF_ADD(DIF_DL, DIF_DR);

                default: break;
            }

            break;
        }

        default: break;
    }

    return NULL;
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
        // TODO: GetVariableValue();
        return ERR_OK;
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
    if (oper == NULL || oper->nArgs != 2 || oper->operation == NULL) return ERR_GET_OP;

    constValue_t newResult = 0;
    err_t calcStat = oper->operation(leftResult, rightResult, &newResult);
    IS_STAT_OK(calcStat);

    *result = newResult;

    return ERR_OK;
    /*
    switch (type) {

        case (OP_ADD): *result = leftResult + rightResult;

        case (OP_SUB): *result = leftResult - rightResult;

        case (OP_MUL): *result = leftResult * rightResult;

        case (OP_DIV): *result = leftResult / rightResult;
        
        default: break;
    } */
}

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(readFrom);
    ASSERT(writeTo);

    struct option longOptions[] = {
        {"database", required_argument, 0, 'd'},
        {"output",   required_argument, 0, 'o'},
        {0, 0, 0, 0}
    };

    int flag = 0;
    int optIndex = 0;

    while ((flag = getopt_long(argc, argv, "d:o:", longOptions, &optIndex)) != -1) {
        switch (flag) {
            case ('d'): *readFrom = optarg; break;
            case ('o'): *writeTo  = optarg; break;
            default: return ERR_INPUT;
        }
    }

    if (!*writeTo) *writeTo = *readFrom;
    if (optind != argc || !*readFrom || !**readFrom || !**writeTo) return ERR_INPUT;

    return ERR_OK;
}

static treeElem_t MakeConstValue(constValue_t value) {
    
    treeElem_t newValue = {};
    newValue.constVal = value;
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
                                        treeNode_t * right ) {

    treeNode_t * newNode = MakeNode(type, value);
    if (!newNode) return NULL;
        
    newNode->left   = left;
    newNode->right  = right;
    newNode->parent = NULL;
        
    if (left)  left->parent  = newNode;
    if (right) right->parent = newNode;

    HTML_MESSAGE(logStream, "The new differs node is:");
    DIF_LOGGING(logStream, newNode);
    
    return newNode;
}

// --------------------------------------------
// Report
// --------------------------------------------

err_t ReportOpen(Report * report,
                 const char * filename,
                 const char * graphFolder) {

    ASSERT(report);
    ASSERT(filename);
    ASSERT(graphFolder);

    FILE * newStream = fopen(filename, "w");
    if (newStream == NULL) return ERR_FILEOPEN;

    if (fprintf(newStream, "\\documentclass{article}\n"
                           "\\usepackage{amsmath}\n"
                           "\\begin{document}\n") < 0) {
        fclose(newStream);
        return ERR_FILEWRITE;
    }

    report->stream      = newStream;
    report->graphFolder = graphFolder;
    report->step        = 0;

    return ERR_OK;
}

static void ReportStep(Report * report) {

    ASSERT(report);

    if (report->step == 0) {
        // PrintDescription("Hello");
        return;
    }

}

err_t ReportClose(Report * report) {

    ASSERT(report);

    if (report->stream == NULL) return ERR_OK;

    err_t status = ERR_OK;
    if (fprintf(report->stream, "\\end{document}\n") < 0) status = ERR_FILEWRITE;
    if (fclose(report->stream) != 0)                      status = ERR_FILEWRITE;

    report->stream = NULL;
    report->graphFolder = NULL;
    report->step = 0;

    return status;
}

