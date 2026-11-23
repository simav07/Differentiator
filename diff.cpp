#include "include/diff.h"
#include "include/report.h"
#include "include/log.h"
#include "include/variables.h"

// TODO: fix report writing
//          a) frac
//          b) ?

/* TODO: singleton

 int * SingletonInt() {
     static int instance = 42;
     return &instance;
 }

*/


static FILE * reportStream = NULL;
static FILE * logStream    = NULL;

#define ReportMessage(format, ...) (fprintf(reportStream, format, ##__VA_ARGS__))

static const char * const DEFAULT_OUTPUT = "report.tex";

static treeElem_t MakeConstValue(constValue_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeVariableValue(varId_t value);
static treeElem_t MakeOperValue(operValue_t value);

static err_t CalcOperationResult(enum NODE_OPER type, constValue_t leftResult,
                                 constValue_t rightResult, constValue_t * result);

static struct treeNode_t * CopySubTree(treeNode_t * node);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                       treeNode_t * left, treeNode_t * right);

static void ReportStep(const treeNode_t * source, const treeNode_t * derivative);
static bool MaySkipReport(const treeNode_t * node);
static void PrintDescription(FILE * reportStream, const treeNode_t * node);
static void WriteTexFormula(FILE * texStream, const treeNode_t * node);

static bool IsPriority(const treeNode_t * node);

err_t StartDifferentiator(const char * database, const char * reportFile, varId_t diffId) {

    ASSERT(database);
    // ReportFile may be NULL

    // TODO: TXLib nightmare
    // TODO: --deepseek, tokens, one time password, ограничить глубину поиска

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = RestoreTree(database, &tree);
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
    IS_STAT_OK(diffStat);

    treeNode_t * newDerivative = TakeDerivative(tree.ficPointer->left, diffId);
    if (!newDerivative) return ERR_DERIVATIVE;
    IS_STAT_OK(AttachLeft(diffTree.ficPointer, newDerivative));
    
    constValue_t result = 0;
    IS_STAT_OK(ComputeNode(diffTree.ficPointer->left, &result));
    printf("Result: %lg\n", result);

    TreeDump(logStream, diffTree.ficPointer); // TODO: huinya

    err_t closeStat = ReportClose(reportStream);
    IS_STAT_OK(closeStat);

    fclose(logStream);
    TreeDtor(&tree);

    return ERR_OK;
}

// ---------------------------------------------------------------
//  DSL (Domain specific language)
// ---------------------------------------------------------------

#define N_LEFT  ((node->left))
#define N_RIGHT ((node->right))

#define DIF_DL (TakeDerivative(N_LEFT, diffId))
#define DIF_DR (TakeDerivative(N_RIGHT, diffId))

#define COPY_DL (CopySubTree(N_LEFT))
#define COPY_DR (CopySubTree(N_RIGHT))

#define DO_MUL(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_MUL), left, right))
#define DO_DIV(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_DIV), left, right))
#define DO_SUB(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_SUB), left, right))
#define DO_ADD(left, right) (MakeDifNode(NODE_OP, MakeOperValue(OP_ADD), left, right))

#define DIF_CONST(val)  (MakeDifNode(NODE_CONST, MakeConstValue(val), NULL, NULL))
#define DIF_VAR(node)   (DIF_CONST(((node->value.varVal == diffId) ? 1 : 0)))

#define DIF_ADD()       (MakeDifNode(NODE_OP,    MakeOperValue(OP_ADD), DIF_DL, DIF_DR))
#define DIF_SUB()       (MakeDifNode(NODE_OP,    MakeOperValue(OP_SUB), DIF_DL, DIF_DR))

/*
#define DIF_MUL(left, right) MakeDifNode(NODE_OP, MakeOperValue(OP_ADD), \
                                          MakeDifNode(NODE_OP, MakeOperValue(OP_MUL), \
                                                               TakeDerivative(left, diffId), CopySubTree(right)), \
                                          MakeDifNode(NODE_OP, MakeOperValue(OP_MUL), \
                                                               CopySubTree(left), TakeDerivative(right, diffId)))
*/

#define DIF_MUL() (MakeDifNode( NODE_OP, MakeOperValue(OP_ADD), \
                                DO_MUL(DIF_DL, COPY_DR), DO_MUL(COPY_DL, DIF_DR) ))

#define DIF_DIV() (DO_DIV (                                                    \
                    DO_SUB( DO_MUL(DIF_DL, COPY_DR), DO_MUL(COPY_DL, DIF_DR) ),\
                    DO_MUL( COPY_DR, COPY_DR )                                 \
                  )                                                            \
                )

struct treeNode_t * TakeDerivative(const treeNode_t * node, varId_t diffId) {

    ASSERT(node);
    ASSERT(IsIdPossible(diffId));

    HTML_MESSAGE(logStream, "The current subtree for differentiation:");
    DIF_LOGGING(logStream, node);

    treeNode_t * derivative = NULL;

    switch (node->type) {
    
        case (NODE_CONST): derivative = DIF_CONST(0);  break;

        case (NODE_VAR):   derivative = DIF_VAR(node); break;

        case (NODE_OP): {
            switch (node->value.opVal) {
            
                case (OP_ADD): derivative = DIF_ADD();  break;

                case (OP_SUB): derivative = DIF_SUB();  break;

                case (OP_MUL): derivative = DIF_MUL(); break;

                case (OP_DIV): derivative = DIF_DIV(); break;    

                default: break;
            }

            break;
        }

        default: break;
    }

    if (!derivative) return NULL;

    if (!MaySkipReport(node))
        ReportStep(node, derivative);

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
                                        treeNode_t * right ) {

    treeNode_t * newNode = CreateNode(type, value);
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

// --------------------------------------------
// Report
// --------------------------------------------

err_t ReportOpen(FILE ** reportStream,
                 const char * filename) {

    ASSERT(reportStream);
    ASSERT(filename);

    FILE * newStream = fopen(filename, "w");
    if (newStream == NULL) return ERR_FILEOPEN;

    if (fprintf(newStream, "\\documentclass{article}\n"
                           "\\usepackage[utf8]{inputenc}\n"
                           "\\usepackage[T2A]{fontenc}\n"
                           "\\usepackage[russian]{babel}\n"
                           "\\usepackage{amsmath}\n"
                           "\\begin{document}\n") < 0) {
        fclose(newStream);
        return ERR_FILEWRITE;
    }

    *reportStream = newStream;

    return ERR_OK;
}

static void ReportStep(const treeNode_t * source, const treeNode_t * derivative) {

    ASSERT(source);
    ASSERT(derivative);

    PrintDescription(reportStream, source);

    ReportMessage("\nИсходное выражение:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, source);
    fprintf(reportStream, "\n\\end{equation*}\n");

    ReportMessage("Полученная производная:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, derivative);
    fprintf(reportStream, "\n\\end{equation*}\n");
}

static bool MaySkipReport(const treeNode_t * node) {

    ASSERT(node);

    if (node->type == NODE_CONST || node->type == NODE_VAR) return true;

    return false;
}

static void WriteTexFormula(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    const bool isPriority = IsPriority(node);

    fprintf(texStream, "{");
    
    if (!isPriority) fprintf(texStream, "(");

    if (node->left) WriteTexFormula(texStream, node->left);
    
    PrintNodeValue(texStream, node);

    if (node->right) WriteTexFormula(texStream, node->right);

    if (!isPriority) fprintf(texStream, ")");

    fprintf(texStream, "}");
}

static bool IsPriority(const treeNode_t * node) {

    ASSERT(node);
    if (!node->parent ||
        node->parent->isFictitious) return true;
    if (node->type != NODE_OP)      return true;

    const OperationInfo * nodeOperInfo = GetOperationInfo(node->value.opVal);
    if (!nodeOperInfo) return true;
    const OperationInfo * parOperInfo  = GetOperationInfo(node->parent->value.opVal);
    if (!parOperInfo) return true;

    uint8_t parentPriority = parOperInfo->priority;
    uint8_t nodePriority   = nodeOperInfo->priority;

    if (nodePriority > parentPriority) return false;

    if (nodePriority == parentPriority &&
        node->parent->right == node &&
        (node->parent->value.opVal == OP_SUB ||
         node->parent->value.opVal == OP_DIV))  return false;

    return true;
}

static void PrintDescription(FILE * reportStream, const treeNode_t * node) {

    ASSERT(reportStream);
    ASSERT(node);

    enum NODE_TYPES type = node->type;
    treeElem_t value     = node->value;
    if (type != NODE_OP) return;

    const OperationInfo * operInfo = GetOperationInfo(value.opVal);
    if (!operInfo) {
        fprintf(reportStream, "Хз что за операция\n");
        return;
    }
    
    fprintf(reportStream, "%s", operInfo->comment);

}

err_t ReportClose(FILE * reportStream) {

    if (!reportStream) return ERR_OK;

    err_t status = ERR_OK;
    if (fprintf(reportStream, "\\end{document}\n") < 0) status = ERR_FILEWRITE;
    if (fclose(reportStream) != 0)                      status = ERR_FILEWRITE;

    return status;
}

