#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"
#include "operations.h"
#include "variables.h"
#include <getopt.h>

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------

err_t StartDifferentiator(const char * database, const char * reportFile, varId_t diffId);

struct treeNode_t * TakeDerivative(const treeNode_t * node, varId_t diffId);

err_t ComputeNode(const treeNode_t * node, constValue_t * result);

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo,
                 varId_t * diffId);

// ----------------------------------------------------------
//   Differentiate functions
// ----------------------------------------------------------

treeNode_t * DiffAdd(const treeNode_t * node, varId_t diffId);
treeNode_t * DiffSub(const treeNode_t * node, varId_t diffId);
treeNode_t * DiffMul(const treeNode_t * node, varId_t diffId);
treeNode_t * DiffDiv(const treeNode_t * node, varId_t diffId);

#endif
