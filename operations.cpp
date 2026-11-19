#include "include/operations.h"

static err_t CalcAdd(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSub(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcMul(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDiv(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcLn(constValue_t left, constValue_t right, constValue_t * result);

static const struct OperationInfo OPERATIONS[OP_COUNT] = {

    {.symbol = "ln", .nArgs = 1, .operation = CalcLn},
    {.symbol = "+",  .nArgs = 2, .operation = CalcAdd},
    {.symbol = "-",  .nArgs = 2, .operation = CalcSub},
    {.symbol = "*",  .nArgs = 2, .operation = CalcMul},
    {.symbol = "/",  .nArgs = 2, .operation = CalcDiv},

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

static err_t CalcSub(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = left - right;

    return ERR_OK;
}

static err_t CalcMul(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = left * right;

    return ERR_OK;
}

static err_t CalcDiv(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    if (right == 0.0) return ERR_COMPUTE; // TODO: fun comment

    *result = left / right;

    return ERR_OK;
}

static err_t CalcLn(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);
    // TODO: check right child

    if (left <= 0.0) return ERR_COMPUTE;

    *result = log(left);

    return ERR_OK;
}
