#ifndef TREE_IO
#define TREE_IO

#include "tree.h"
#include "errors.h"

#define LEN_LIMIT "127"

void PrintTreePrefix(FILE * stream, const treeNode_t * node);
void PrintTreeInfix(FILE * stream, const treeNode_t * node);

err_t RestoreTree(const char * filename, binTree * tree);

err_t FillOrderDataBuffer(const char * filename, char ** buffer);

err_t MakeTree(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree);

const char * ReadBuffer(const char * beginData, enum NODE_TYPES * type, treeElem_t * data);

err_t SetNodeData(const char * operBuffer, enum NODE_TYPES * type, treeElem_t * value);

void PrintNodeValue(FILE * stream, const treeNode_t * node);

#endif
