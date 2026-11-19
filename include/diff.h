#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"
#include <getopt.h>

typedef err_t (* operationFunc)(constValue_t left,
                                constValue_t right,
                                constValue_t * result);

struct OperationInfo {
    const char * symbol;
    uint8_t nAgs;
    operationFunc operation;
};

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------

struct treeNode_t * TakeDerivative(const treeNode_t * node);

err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo);

#endif
