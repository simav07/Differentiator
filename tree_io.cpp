#include "include/tree_io.h"
#include "include/file_io.h"

void PrintTree(FILE * stream, const treeNode_t * node) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "(");
    fprintf(stream, TREE_ELEM_T, node->value);

    if (node->left) PrintTree(stream, node->left);
    else            fprintf(stream, NULL_CHILD);
    
    if (node->right) PrintTree(stream, node->right);
    else             fprintf(stream, NULL_CHILD);

    fprintf(stream, ")");

}

err_t RestoreTree(const char * filename, binTree * tree) {

    ASSERT(filename);
    ASSERT(tree);
    
    if (tree->ficPointer != NULL &&
    (tree->ficPointer->left != NULL ||
     tree->ficPointer->right != NULL)) return ERR_OCCUPIED;

    char * buffer  = NULL;
    err_t fillStat = FillOrderDataBuffer(filename, &buffer);
    IS_STAT_OK(fillStat);

    const char * cursor = buffer;

    treeNode_t * newRoot = NULL;
    err_t makeStat = MakeTree(&cursor, tree->ficPointer, &newRoot);
    IS_STAT_OK(makeStat);
    if (!newRoot) return ERR_RESTORE;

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

    treeNode_t * newSubTree = NULL;

    if (**buffer == '(') {
    
        treeElem_t newValue = 0;
        const char * nextPtr = FGetNodeData(*buffer + 1, &newValue);
        if (!nextPtr) return ERR_GET_ORDER;
        *buffer = nextPtr;

        treeNode_t * newNode = MakeNode(newValue);
        free(newValue);
        if (!newNode) return ERR_MAKE_NODE;

        treeNode_t * leftSubTree  = NULL;
        treeNode_t * rightSubTree = NULL;

        err_t leftStat = MakeTree(buffer, newNode, &leftSubTree);
        IS_STAT_OK(leftStat);
        
        err_t rightStat = MakeTree(buffer, newNode, &rightSubTree);
        IS_STAT_OK(rightStat);
        
        newNode->left   = leftSubTree;
        newNode->right  = rightSubTree;
        newNode->parent = parent;
        newSubTree      = newNode;
    }
    
    if (**buffer == '#') {
        (*buffer)++;
        *newTree = NULL;
        return ERR_OK;
    }

    if (**buffer == ')') {
        (*buffer)++;
        *newTree = newSubTree;
        return ERR_OK;
    }
    
    ASSERT(*buffer);
    return ERR_RESTORE;
}

const char * FGetNodeData(const char * beginData, treeElem_t * data) {

    char buffer[MAX_NODE_MESSAGE] = "";
    int offset = 0;
    err_t readStat = sscanf(beginData, "%" LEN_LIMIT "[^)#(]%n", buffer, &offset);
    if (readStat != 1) return NULL;

    err_t setStat = SetNodeData(buffer, data);
    if (setStat != ERR_OK) {
        *data = TREE_POISON;
        return NULL;
    }

    return beginData + offset;
}

err_t SetNodeData(const char * message, treeElem_t * data) {

    ASSERT(message);
    ASSERT(data);
    
    treeElem_t newData = strdup(message);
    if (newData == NULL) return ERR_READ_DATA;

    *data = newData; // check NULL
    return ERR_OK;
}

