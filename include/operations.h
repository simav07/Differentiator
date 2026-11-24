#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdint.h>
#include <math.h>
#include "tree.h"
#include "errors.h"

typedef err_t (* operationFunc)(constValue_t left,
                                constValue_t right,
                                constValue_t * result);

struct OperationInfo {
    const char * symbol;
    uint8_t nArgs;
    uint8_t priority;
    operationFunc operation;
    const char * comment;
};

const struct OperationInfo * GetOperationInfo(enum NODE_OPER operNum);


#endif
