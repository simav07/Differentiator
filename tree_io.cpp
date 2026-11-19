#include "include/tree_io.h"
#include "include/file_io.h"
#include <ctype.h>

static enum NODE_TYPES GetOperatorType(const char * operBuffer);
static err_t GetConstValue(const char * operBuffer, constValue_t * newValue);
static err_t GetVarValue(const char * operBuffer, varValue_t * newValue);
static err_t GetOperValue(const char * operBuffer, operValue_t * newValue);

void PrintTreePrefix(FILE * stream, const treeNode_t * node) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "(");
    PrintNodeValue(stream, node);

    if (node->left) PrintTreePrefix(stream, node->left);
    else            fprintf(stream, NULL_CHILD);
    
    if (node->right) PrintTreePrefix(stream, node->right);
    else             fprintf(stream, NULL_CHILD);

    fprintf(stream, ")");

}

void PrintTreeInfix(FILE * stream, const treeNode_t * node) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "(");
    
    if (node->left) PrintTreePrefix(stream, node->left);
    else            fprintf(stream, NULL_CHILD);
    
    PrintNodeValue(stream, node);

    if (node->right) PrintTreePrefix(stream, node->right);
    else             fprintf(stream, NULL_CHILD);

    fprintf(stream, ")");

}

err_t RestoreTree(const char * filename, binTree * tree) {

    ASSERT(filename);
    ASSERT(tree);

    if (!tree->ficPointer) return ERR_FICT;
    
    if (tree->ficPointer != NULL &&
    (tree->ficPointer->left != NULL ||
     tree->ficPointer->right != NULL)) return ERR_OCCUPIED;

    char * buffer  = NULL;
    err_t fillStat = FillOrderDataBuffer(filename, &buffer);
    IS_STAT_OK(fillStat);

    const char * cursor = buffer;

    treeNode_t * newRoot = NULL;
    err_t makeStat = MakeTree(&cursor, tree->ficPointer, &newRoot);

    if (makeStat != ERR_OK || !newRoot) {
        if (newRoot) {
            newRoot->parent = NULL;
            DeleteSubTree(newRoot);
        }

        free(buffer);
        return makeStat != ERR_OK ? makeStat : ERR_RESTORE;
    }

    tree->ficPointer->left = newRoot;

    free(buffer);
    return ERR_OK;
}

err_t FillOrderDataBuffer(const char * filename, char ** buffer) {

    ASSERT(filename);
    ASSERT(buffer);
    
   FileStat treeOrder = {};

    if (!ReadTxtFile(filename, "r", &treeOrder)) return ERR_READ_DATA;
    
    *buffer = (char *)treeOrder.text_ptr;
    
    free(treeOrder.index);
    return ERR_OK;
}

// const char * buffer = "(30(10##)(20##))";

err_t MakeTree(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(newTree);
    ASSERT(parent);

    *newTree = NULL;

    if (**buffer == '#') {
        (*buffer)++;
        return ERR_OK;
    }

    treeNode_t * newSubTree = NULL;

    if (**buffer == '(') {
    
        treeElem_t newValue = {};
        enum NODE_TYPES type = NODE_NONE;
        const char * nextPtr = ReadBuffer(*buffer + 1, &type, &newValue);
        if (!nextPtr) return ERR_GET_ORDER;
        *buffer = nextPtr;

        treeNode_t * newNode = MakeNode(type, newValue);
        if (!newNode) return ERR_MAKE_NODE;

        treeNode_t * leftSubTree  = NULL;
        treeNode_t * rightSubTree = NULL;

        err_t leftStat = MakeTree(buffer, newNode, &leftSubTree);
        if (leftStat != ERR_OK) {
            DeleteSubTree(newNode);
            return leftStat;
        }
        newNode->left = leftSubTree;
        
        err_t rightStat = MakeTree(buffer, newNode, &rightSubTree);
        if (rightStat != ERR_OK) {
            DeleteSubTree(newNode);
            return rightStat;
        }
        
        newNode->left   = leftSubTree;
        newNode->right  = rightSubTree;
        newSubTree      = newNode;
    }

    if (newSubTree && **buffer == ')') {
        (*buffer)++;
        newSubTree->parent = parent;
        *newTree = newSubTree;
        return ERR_OK;
    }

    if (newSubTree) DeleteSubTree(newSubTree);
    
    ASSERT(*buffer);
    return ERR_RESTORE;
}

const char * ReadBuffer(const char * beginData, enum NODE_TYPES * type, treeElem_t * data) {

    ASSERT(beginData);
    ASSERT(type);
    ASSERT(data);

    char buffer[MAX_NODE_MESSAGE] = "";
    int offset = 0;
    err_t readStat = sscanf(beginData, "%" LEN_LIMIT "[^)#(]%n", buffer, &offset);
    if (readStat != 1) return NULL;

    err_t setStat = SetNodeData(buffer, type, data);
    if (setStat != ERR_OK) {
        *type = TREE_POISON;
        return NULL;
    }

    return beginData + offset;
}

err_t SetNodeData(const char * operBuffer, enum NODE_TYPES * type, treeElem_t * value) {

    ASSERT(operBuffer);
    ASSERT(value);
    ASSERT(type);

    enum NODE_TYPES newType = GetOperatorType(operBuffer);
    treeElem_t newData = {};

    switch (newType) {

        case (NODE_CONST): {
            constValue_t newValue = 0;
            err_t getStat = GetConstValue(operBuffer, &newValue);
            IS_STAT_OK(getStat);
            newData.constVal = newValue;
            break;
        }

        case (NODE_VAR): {
            varValue_t newValue = 0;
            err_t getStat = GetVarValue(operBuffer, &newValue);
            IS_STAT_OK(getStat);
            newData.varVal = newValue;
            break;
        }

        case (NODE_OP): {
            operValue_t newValue = OP_ADD;
            err_t getStat = GetOperValue(operBuffer, &newValue);
            IS_STAT_OK(getStat);
            newData.opVal = newValue;
            break;
        }

        default: return ERR_OP;
    }

    *value = newData;
    *type = newType;
    return ERR_OK;
}

static enum NODE_TYPES GetOperatorType(const char * operBuffer) {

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

static err_t GetConstValue(const char * operBuffer, constValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    constValue_t value = 0;
    int offset = 0;
    int count = sscanf(operBuffer, CONST_TYPE "%n", &value, &offset);
    if (count != 1 || operBuffer[offset] != '\0') return ERR_GET_CONST;

    *newValue = value;

    return ERR_OK;
}

static err_t GetVarValue(const char * operBuffer, varValue_t * newValue) {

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

static err_t GetOperValue(const char * operBuffer, operValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    if (strlen(operBuffer) != 1) return ERR_GET_OP;

    int operation = (unsigned char)*operBuffer;

    switch (operation) {

        CASE_OPERATION('*', OP_MUL);
        CASE_OPERATION('+', OP_ADD);
        CASE_OPERATION('-', OP_SUB);
        CASE_OPERATION('/', OP_DIV);

        default: return ERR_GET_OP;
    }

    return ERR_OK;
}
