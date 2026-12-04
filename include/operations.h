#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdint.h>
#include <math.h>
#include "tree.h"
#include "errors.h"

struct DiffContext;

typedef treeNode_t * (* derivativeFunc)(const treeNode_t * node, const DiffContext * ctx);
typedef void         (* printRule)(FILE * texStream, const treeNode_t * node, const VarTable * table);

typedef err_t (* operationFunc)(constValue_t left,
                                constValue_t right,
                                constValue_t * result);

struct Operation {
    const char * symbol;
    uint8_t nArgs;
    uint8_t priority;
    derivativeFunc differentiate;
    operationFunc  operation;
    printRule texRule;

    const char * comment;
};

const struct Operation * GetOperationInfo(operValue_t operNum);

operValue_t GetOperationId(const char * name, const size_t len);

#endif
