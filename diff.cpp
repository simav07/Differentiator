#include "include/diff.h"

#include <ctype.h>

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
    4. 
*/

// ---------------------------------------------------------------
//  DLS
// ---------------------------------------------------------------
#define DIF_CONST(val) (MakeDifNode(NODE_CONST, MakeConstValue(val), NULL, NULL))

#define DIF_DL (TakeDerivative(node->left))
#define DIF_DR (TakeDerivative(node->right))

enum NODE_TYPES GetOperatorType(const char * operBuffer) {

    ASSERT(operBuffer);

    // FIXME: why functions like GetOperValue always start? what about const buffer?
    // it is shit
    operValue_t operValue = OP_ADD;
    if (GetOperValue(operBuffer, &operValue) == ERR_OK) return NODE_OP;

    varValue_t varValue = 0;
    if (GetVarValue(operBuffer, &varValue) == ERR_OK) return NODE_VAR;

    constValue_t constValue = 0;
    if (GetConstValue(operBuffer, &constValue) == ERR_OK) return NODE_CONST;

    return NODE_NONE;
}

err_t GetConstValue(const char * operBuffer, constValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    constValue_t value = 0;
    int offset = 0;
    int count = sscanf(operBuffer, CONST_TYPE "%n", &value, &offset);
    if (count != 1 || operBuffer[offset] != '\0') return ERR_GET_CONST;

    *newValue = value;

    return ERR_OK;
}

err_t GetVarValue(const char * operBuffer, varValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    if (strlen(operBuffer) != 1 || !isalpha(*operBuffer)) return ERR_INPUT;

    char value = '\0';
    int count = sscanf(operBuffer, VAR_TYPE, &value);
    if (count != 1) return ERR_INPUT;

    *newValue = (unsigned char)value;

    return ERR_OK;
}

#define CASE_OPERATION(symbol, enumValue) case symbol: \
                                            *newValue = enumValue; \
                                            break;

err_t GetOperValue(const char * operBuffer, operValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    if (strlen(operBuffer) != 1) return ERR_GET_OP;

    int operation = (unsigned char)*operBuffer;

    switch (operation) {

        CASE_OPERATION('*', OP_MUL);
        CASE_OPERATION('+', OP_ADD);
        CASE_OPERATION('-', OP_SUB);

        default: return ERR_GET_OP;
    }

    return ERR_OK;
}

/*

static union NodeValue MakeConstValue(constValue_t value) {

    union NodeValue newValue = {};
    newValue.constVal = value;
    return newValue;
}

static struct treeNode_t * MakeDifNode(enum NODE_TYPES type,
                                      union NodeValue value,
                                      treeNode_t * left,
                                      treeNode_t * right) {

    treeNode_t * newNode = MakeNode(type, value);
    if (!newNode) return NULL;

    newNode->type   = type;
    newNode->value  = value;
    newNode->left   = left;
    newNode->right  = right;
    newNode->parent = NULL;

    if (left)  left->parent  = newNode;
    if (right) right->parent = newNode;

    return newNode;
}

static struct treeNode_t * TakeDerivative(const treeNode_t * node) {

    ASSERT(node);

    switch (node->type) {
    
        case (NODE_CONST): return DIF_CONST(0);
        case (NODE_VAR):   return DIF_CONST(1);

        case (NODE_OP):
            switch (node->value.opVal) {
            
                case (OP_ADD): break; // TODO: derivative of addition
                default: break;
            
            }
            break;

        default: break;

    }

    return NULL;
}

*/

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
