#include "../include/operations.h"
#include "../include/diff.h"
#include "../include/report.h"

static err_t CalcAdd   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSub   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcMul   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDiv   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcLn    (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcDeg   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcSin   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcCos   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcTg    (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcCtg   (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcSin(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcCos(constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcArcTg (constValue_t left, constValue_t right, constValue_t * result);
static err_t CalcExp   (constValue_t left, constValue_t right, constValue_t * result);

/*static*/ const char * const OP_COMMENTS[OP_COUNT] = {
    "Давайте продифференцируем простенькое выражение логарифма. "
    "В силу натуральности логарифма обратимся к величине, обратной его аргументу. "
    "Положительность последнего будем считать обеспеченной постановкой задачи. ",

    "Взятие производной суммы - крайне тривиальная задача в дифференцировании, "
    "не будем на ней долго останавливаться. "
    "В силу аддитивности оператора дифференцирования результат получается "
    "почленным применением указанного оператора. Доказательство читатель без труда восстановит самостоятельно. ",
    
    "Вычитание вообще можно заменить сложением, поэтому все понятно. "
    "Случай вычитания сводится к предыдущему умножением второго слагаемого на константу, "
    "значение которой однозначно восстанавливается по знаку операции. ",

    "Умножение крайне интересная операция, воспользуемся правилом Лейбница. "
    "Первое слагаемое получается фиксацией второго сомножителя, а второе --- симметричным рассуждением. "
    "Нумерация сомножителей условна, порядок рассуждений существенен для его изложения. ",

    "Производную частного знает каждый уважающий себя выпускник старшей школы. "
    "Посчитаем отдельно чему равна производная числителя, знаменателя, подставим в формулу. "
    "Предположение о ненулевом знаменателе сохраняет силу и после возведения его в квадрат. "
    "Проверку порядка слагаемых в числителе оставляем в качестве упражнения. ",

    "Перед нами возведение в степень. Рассмотрим более детально основание и показатель степени. "
    "Случай постоянного показателя отличается от случая постоянного основания тем, "
    "что в первом случае постоянен показатель. Остальные случаи рассматриваются аналогично с учётом их отличий. ",

    "Возьмём производную синуса. "
    "Переход к косинусу осуществляется при сохранении аргумента. "
    "Последний, однако, подлежит дифференцированию в качестве отдельного множителя. ",

    "Возьмём производную косинуса. "
    "Знак перед синусом определяется сравнением с формулой для производной синуса "
    "с учётом того обстоятельства, что дифференцируется косинус. ",

    "Возьмём производную тангенса. "
    "Точки обращения косинуса в нуль исключаются ещё до начала рассуждения. "
    "Дальнейшее отсутствие этих точек в рассуждении подтверждает правомерность их исключения. ",

    "Возьмём производную котангенса. "
    "С точностью до знака получаем величину, обратную квадрату синуса. "
    "Точность до знака в данном случае недостаточна. ",

    "Возьмём производную арксинуса. "
    "Знак квадратного корня определяется выбором ветви обратной функции. "
    "Вопрос о концах интервала к настоящему вычислению не относится по причине открытости интервала. ",

    "Возьмём производную арккосинуса. "
    "По сравнению с предыдущим случаем меняется лишь знак. "
    "Читателю предлагается установить, какой именно знак изменился и в какую сторону. ",

    "Возьмём производную арктангенса. "
    "Положительность знаменателя следует из наличия в нём положительного слагаемого "
    "при неотрицательности оставшегося. Подробности этого перехода опускаются. ",

    "Возьмём производную экспоненты. "
    "Экспонента воспроизводится с тем же аргументом. "
    "Производная аргумента, как обычно, выносится отдельным множителем. ",
};

static const struct Operation OPERATIONS[OP_COUNT] = {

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
    
    {.symbol = "^",  .nArgs = 2, .priority = 2, .differentiate = DiffPow,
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

    {.symbol = "exp",    .nArgs = 1, .priority = 2, .differentiate = DiffExp,
     .operation = CalcExp, .texRule = PrintExp, .comment = OP_COMMENTS[OP_EXP]},
};

const struct Operation * GetOperationInfo(operValue_t operNum) {
    
    if (operNum >= OP_COUNT) return NULL;
    if (OPERATIONS[operNum].symbol == NULL) return NULL;

    return &OPERATIONS[operNum];
}

operValue_t GetOperationId(const char * name, const size_t len) {

    ASSERT(name);

    for (size_t i = 0; i < OP_COUNT; i++) {

        if (strncmp(name, OPERATIONS[i].symbol, len) == 0) return (operValue_t)(i);

    }

    return OP_NONE;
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

    // TODO: fun comment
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

static err_t CalcExp(constValue_t left, constValue_t right, constValue_t * result) {

    ASSERT(result);

    *result = exp(left);
    return ERR_OK;
}
