#ifndef TREE
#define TREE

typedef char * treeElem_t;
typedef int    err_t;

#define TREE_ELEM_T "%s"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#include "debug.h"
#include "colors.h"
#include "errors.h"

#define NULL_CHILD  "#"

struct treeNode_t {

    treeElem_t value;
    
    treeNode_t * left;
    treeNode_t * right;
    treeNode_t * parent;

    bool isFictitious;
};

struct binTree {
    treeNode_t * ficPointer;
};

static char TREE_POISON[] = "NONE";

const size_t MAX_NODE_MESSAGE = 128;

err_t TreeCtor(binTree * tree);
void  TreeDtor(binTree * tree);

struct treeNode_t * MakeNode(treeElem_t val);
// err_t DeleteNode(treeNode_t * node);

err_t SetNodeValue(treeNode_t * node, treeElem_t val);
err_t GetNodeValue(treeNode_t * node, treeElem_t * val);

// struct treeNode_t * FindReplacementForDelete(treeNode_t * node);
// struct treeNode_t * GetReplacementNode(treeNode_t * node);

err_t AttachLeft (treeNode_t * parent, treeNode_t * child);
err_t AttachRight(treeNode_t * parent, treeNode_t * child);

err_t CheckAttachPossibility(const treeNode_t * parent, const treeNode_t * child);
err_t AddNumberNode(binTree * tree, treeElem_t number);

err_t DeleteSubTree(treeNode_t * node);
err_t UnlinkSubTree(treeNode_t * node);

void NodeDump (FILE * stream, const treeNode_t * node);

err_t NodeVerify(const treeNode_t * node);
err_t TreeVerify(const binTree * tree);

bool IsPoison(treeElem_t value);
bool IsRoot  (const treeNode_t * node);

#endif
