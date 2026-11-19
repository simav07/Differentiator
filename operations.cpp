#include "include/operations.h"

static err_t CalcAdd(constValue_t left, constValue_t right, constValue_t * result);

static const struct OperationInfo OPERATIONS[OP_COUNT] = {

    {.symbol = "ln", .nArgs = 1, .operation = NULL},
    {.symbol = "+",  .nArgs = 2, .operation = CalcAdd},
    {.symbol = "-",  .nArgs = 2, .operation = NULL},
    {.symbol = "*",  .nArgs = 2, .operation = NULL},
    {.symbol = "/",  .nArgs = 2, .operation = NULL},

};

const struct OperationInfo * GetOperationInfo(enum NODE_OPER operNum) {
    
    if ((unsigned int)operNum >= (unsigned int)OP_COUNT) return NULL;
    if (OPERATIONS[operNum].symbol == NULL) return NULL;

    return &OPERATIONS[operNum];
}

static err_t CalcAdd(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = left + right;

    return ERR_OK;
}
