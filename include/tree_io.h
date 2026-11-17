#ifndef TREE_IO
#define TREE_IO

#include "tree.h"

#define LEN_LIMIT "127"

void PrintTree(FILE * stream, const treeNode_t * node);

err_t RestoreTree(const char * filename, binTree * tree);

err_t FillOrderDataBuffer(const char * filename, char ** buffer);

err_t MakeTree(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree);

const char * FGetNodeData(const char * beginData, treeElem_t * data);

err_t SetNodeData(const char * message, treeElem_t * data);

#endif
