#include "include/diff.h"

// TODO: function that includes loading diff tree, calculating, logging,
//       and printing result
// TODO: array with values of variables (for x for example)
// TODO: CopySubTree()

static treeElem_t MakeConstValue(constValue_t value);
// TODO: MakeVarValue()
static treeElem_t MakeOperValue(operValue_t value);

static err_t CalcOperationResult(enum NODE_OPER type, constValue_t leftResult,
                                 constValue_t rightResult, constValue_t * result);

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                                      treeNode_t * left, treeNode_t * right);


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



    
// ---------------------------------------------------------------
//  DLS
// ---------------------------------------------------------------

#define DIF_DL (TakeDerivative(node->left))
#define DIF_DR (TakeDerivative(node->right))

#define DIF_CONST(val)        (MakeDifNode(NODE_CONST, MakeConstValue(val), NULL, NULL))
#define DIF_ADD(left, right)  (MakeDifNode(NODE_OP,    MakeOperValue(OP_ADD), left, right))

struct treeNode_t * TakeDerivative(const treeNode_t * node) {

    ASSERT(node);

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
    
    return newNode;
}
