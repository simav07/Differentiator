#include "../include/operations.h"
#include "../include/diff.h"
#include "../include/report.h"

static err_t CalcAdd(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSub(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcMul(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDiv(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcLn(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDeg(constValue_t left, constValue_t right, constValue_t * result);

struct DegreeRule {
    const char * comment;
    treeNode_t * (* differentiate)(const treeNode_t * node, const DiffContext * ctx);
};

const char * const OP_COMMENTS[OP_COUNT] = {
    "Давайте продифференцируем простенькое выражение логарифма. ",

    "Взятие производной суммы - крайне тривиальная задача в дифференцировании, "
    "не будем на ней долго останавливаться. ",
    
    "Вычитание вообще можно заменить сложением, поэтому все понятно. ",

    "Умножение крайне интересная операция, воспользуемся правилом Лейбница. ",

    "Производную частного знает каждый уважающий себя выпускник старшей школы. "
    "Посчитаем отдельно чему равна производная числителя, знаменателя, подставим в формулу. ",

    "Перед нами возведение в степень. Рассмотрим более детально основание и показатель степени. ",
};

static const struct OperationInfo OPERATIONS[OP_COUNT] = {

    {.symbol = "ln", .nArgs = 1, .priority = 2, .differentiate = NULL,
     .operation = CalcLn, .texRule = NULL, .comment = OP_COMMENTS[OP_LN]},
    {.symbol = "+",  .nArgs = 2, .priority = 4, .differentiate = DiffAdd,
     .operation = CalcAdd, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_ADD]},

    {.symbol = "-",  .nArgs = 2, .priority = 4, .differentiate = DiffSub, 
     .operation = CalcSub, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_SUB]},

    {.symbol = "*",  .nArgs = 2, .priority = 3, .differentiate = DiffMul,
     .operation = CalcMul, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_MUL]},
    
    {.symbol = "/",  .nArgs = 2, .priority = 3, .differentiate = DiffDiv,
     .operation = CalcDiv, .texRule = PrintDiv, .comment = OP_COMMENTS[OP_DIV]},
    
    {.symbol = "^",  .nArgs = 2, .priority = 2, .differentiate = NULL, 
     .operation = CalcDeg, .texRule = NULL, .comment = OP_COMMENTS[OP_DEG]},
};

const struct OperationInfo * GetOperationInfo(operValue_t operNum) {
    
    // TODO: check operNum < opCount
    if ((unsigned int)operNum >= (unsigned int)OP_COUNT) return NULL;
    if (OPERATIONS[operNum].symbol == NULL) return NULL;

    return &OPERATIONS[operNum];
}

treeNode_t * DiffDegreeConst() {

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



static err_t CalcDeg(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    // TODO: complite

    *result = pow((float)left, (float)right);

    return ERR_OK;
}
