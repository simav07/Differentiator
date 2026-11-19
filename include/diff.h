#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"
#include "operations.h"
#include <getopt.h>

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------

struct treeNode_t * TakeDerivative(const treeNode_t * node);
err_t CalcOperationResult(enum NODE_OPER type, constValue_t leftResult,
                                 constValue_t rightResult, constValue_t * result);

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo);

#endif
