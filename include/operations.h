#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdint.h>
#include <math.h>
#include "tree.h"
#include "errors.h"

typedef treeNode_t * (* derivativeFunc)(const treeNode_t * node, varId_t diffId); // TODO: Get struct expression

typedef err_t (* operationFunc)(constValue_t left,
                                constValue_t right,
                                constValue_t * result);

struct OperationInfo {
    const char * symbol;
    uint8_t nArgs;
    uint8_t priority;
    derivativeFunc differentiate;
    operationFunc  operation;

    const char * comment;
};

const struct OperationInfo * GetOperationInfo(operValue_t operNum);


#endif