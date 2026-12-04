#ifndef TREE
#define TREE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#include "debug.h"
#include "colors.h"
#include "errors.h"

#define NULL_CHILD  "#"

#define CONST_TYPE "%lg"
#define VAR_TYPE   "%c"

enum NODE_TYPES {
    NODE_OP,
    NODE_VAR,
    NODE_CONST,
    NODE_NONE,
};

enum NODE_OPER {
    OP_LN,

    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_DEG,

    OP_SIN,
    OP_COS,
    OP_TG,
    OP_CTG,
    OP_ARCSIN,
    OP_ARCCOS,
    OP_ARCTG,
    OP_EXP,

    OP_COUNT,
    OP_NONE,
};

typedef double         constValue_t;
typedef ssize_t        varId_t;
typedef enum NODE_OPER operValue_t;

struct VarTable;

union NodeValue {
    constValue_t constVal;
    varId_t      varVal;
    operValue_t  opVal;
};

typedef union NodeValue treeElem_t;

struct treeNode_t {

    enum NODE_TYPES type;
    treeElem_t value;
    
    treeNode_t * left;
    treeNode_t * right;
    treeNode_t * parent;

    bool isFictitious;
};

struct binTree {
    treeNode_t * ficPointer;
};

const enum NODE_TYPES TREE_POISON = NODE_NONE;

const size_t MAX_NODE_MESSAGE = 128;

treeNode_t * CreateTypeNode( NODE_TYPES type,
                             treeElem_t value,
                             treeNode_t * left,
                             treeNode_t * right);

// -------------------------------------------------
// DSL
// -------------------------------------------------

#define CREATE_MUL(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_MUL), left, right))
#define CREATE_DIV(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_DIV), left, right))
#define CREATE_SUB(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_SUB), left, right))
#define CREATE_ADD(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_ADD), left, right))
#define CREATE_DEG(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_DEG), left, right))
#define CREATE_LN(left)         (CreateTypeNode(NODE_OP, MakeOperValue(OP_LN),  left, NULL))
#define CREATE_SIN(left)        (CreateTypeNode(NODE_OP, MakeOperValue(OP_SIN), left, NULL))
#define CREATE_COS(left)        (CreateTypeNode(NODE_OP, MakeOperValue(OP_COS), left, NULL))

err_t TreeCtor(binTree * tree);
void  TreeDtor(binTree * tree);

struct treeNode_t * CreateNode(enum NODE_TYPES type, treeElem_t val);
// err_t DeleteNode(treeNode_t * node);

err_t SetNodeValue(treeNode_t * node, enum NODE_TYPES type, treeElem_t val);
err_t GetNodeValue(treeNode_t * node, enum NODE_TYPES * type, treeElem_t * val);

// struct treeNode_t * FindReplacementForDelete(treeNode_t * node);
// struct treeNode_t * GetReplacementNode(treeNode_t * node);

err_t AttachLeft (treeNode_t * parent, treeNode_t * child);
err_t AttachRight(treeNode_t * parent, treeNode_t * child);

err_t CheckAttachPossibility(const treeNode_t * parent, const treeNode_t * child);
err_t AddNumberNode(binTree * tree, treeElem_t number);

err_t DeleteSubTree(treeNode_t * node);
err_t UnlinkSubTree(treeNode_t * node);
size_t CountLeaves(const treeNode_t * node);

void NodeDump (FILE * stream, const treeNode_t * node, const VarTable * table);

err_t NodeVerify(const treeNode_t * node);
err_t TreeVerify(const binTree * tree);

treeNode_t * CopySubTree(const treeNode_t * node);

treeElem_t MakeConstValue(constValue_t value);
treeElem_t MakeVariableValue(varId_t value);
treeElem_t MakeOperValue(operValue_t value);


bool IsPoison(enum NODE_TYPES type);
bool IsRoot  (const treeNode_t * node);

#endif
