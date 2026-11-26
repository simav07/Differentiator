#include "../include/operations.h"
#include "../include/diff.h"
#include "../include/report.h"

static err_t CalcAdd(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSub(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcMul(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDiv(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcLn(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDeg(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSin(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcCos(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcTg(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcCtg(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcSin(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcCos(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcTg(constValue_t left, constValue_t right, constValue_t * result);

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

    "Возьмём производную синуса. ",
    "Возьмём производную косинуса. ",
    "Возьмём производную тангенса. ",
    "Возьмём производную котангенса. ",
    "Возьмём производную арксинуса. ",
    "Возьмём производную арккосинуса. ",
    "Возьмём производную арктангенса. ",
};

static const struct OperationInfo OPERATIONS[OP_COUNT] = {

    {.symbol = "ln", .nArgs = 1, .priority = 2, .differentiate = DiffLn,
     .operation = CalcLn, .texRule = PrintLn, .comment = OP_COMMENTS[OP_LN]},
    {.symbol = "+",  .nArgs = 2, .priority = 4, .differentiate = DiffAdd,
     .operation = CalcAdd, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_ADD]},

    {.symbol = "-",  .nArgs = 2, .priority = 4, .differentiate = DiffSub, 
     .operation = CalcSub, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_SUB]},

    {.symbol = "*",  .nArgs = 2, .priority = 3, .differentiate = DiffMul,
     .operation = CalcMul, .texRule = PrintInfix, .comment = OP_COMMENTS[OP_MUL]},
    
    {.symbol = "/",  .nArgs = 2, .priority = 3, .differentiate = DiffDiv,
     .operation = CalcDiv, .texRule = PrintDiv, .comment = OP_COMMENTS[OP_DIV]},
    
    {.symbol = "^",  .nArgs = 2, .priority = 2, .differentiate = DiffDeg,
     .operation = CalcDeg, .texRule = PrintDeg, .comment = OP_COMMENTS[OP_DEG]},

    {.symbol = "sin",    .nArgs = 1, .priority = 2, .differentiate = DiffSin,
     .operation = CalcSin, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_SIN]},

    {.symbol = "cos",    .nArgs = 1, .priority = 2, .differentiate = DiffCos,
     .operation = CalcCos, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_COS]},

    {.symbol = "tg",     .nArgs = 1, .priority = 2, .differentiate = DiffTg,
     .operation = CalcTg, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_TG]},

    {.symbol = "ctg",    .nArgs = 1, .priority = 2, .differentiate = DiffCtg,
     .operation = CalcCtg, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_CTG]},

    {.symbol = "arcsin", .nArgs = 1, .priority = 2, .differentiate = DiffArcSin,
     .operation = CalcArcSin, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_ARCSIN]},

    {.symbol = "arccos", .nArgs = 1, .priority = 2, .differentiate = DiffArcCos,
     .operation = CalcArcCos, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_ARCCOS]},

    {.symbol = "arctg",  .nArgs = 1, .priority = 2, .differentiate = DiffArcTg,
     .operation = CalcArcTg, .texRule = PrintFunc, .comment = OP_COMMENTS[OP_ARCTG]},
};

const struct OperationInfo * GetOperationInfo(operValue_t operNum) {
    
    // TODO: check operNum < opCount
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



static err_t CalcDeg(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = pow(left, right);

    return ERR_OK;
}

static err_t CalcSin(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = sin(left);

    return ERR_OK;
}

static err_t CalcCos(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = cos(left);

    return ERR_OK;
}

static err_t CalcTg(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = tan(left);

    return ERR_OK;
}

static err_t CalcCtg(constValue_t left, constValue_t right, constValue_t * result) {

    return CalcDiv(cos(left), sin(left), result);
}

static err_t CalcArcSin(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    if (left < -1.0 || left > 1.0) return ERR_COMPUTE;

    *result = asin(left);

    return ERR_OK;
}

static err_t CalcArcCos(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    if (left < -1.0 || left > 1.0) return ERR_COMPUTE;

    *result = acos(left);

    return ERR_OK;
}

static err_t CalcArcTg(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = atan(left);

    return ERR_OK;
}
