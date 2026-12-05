/*
{16 + 3 * 2}

G ::= E$
E ::= T{[+ -]T}*
T ::= D{[* /]D}*
D ::= P{^P}?
P ::= '('E')' | [sin, cos, tg, ctg, exp, ln, arcsin, arccos, arctg] | V | N
V ::= [A-Za-z_][A-Za-z_0-9]*
N ::= [-]?['0' - '9']+

Изотерические языки программирования (Шекспир)
ded32.ru Даня Байгушев - трансляция
*/

#include <ctype.h>
#include "../include/diff.h"
#include "../include/variables.h"
#include "../include/operations.h"
#include "../include/colors.h"
#include "../include/parser.h"

struct OperParams {
    const char * name;
    size_t length;
};

const char FIN_SYM = '$';

static const OperParams OPERATIONS[OP_COUNT] = {
                                            {"ln", 2}, {"+", 1}, {"-", 1}, {"*", 1}, {"/", 1}, 
                                            {"^", 1}, {"sin", 3}, {"cos", 3}, {"tg", 2}, {"ctg", 3},
                                            {"arcsin", 6}, {"arccos", 6}, {"arctg", 5}, {"exp", 3}
                                        };

#define PRINT_ERROR(tkn) PrintSyntaxError(tkn, __FILE__, __PRETTY_FUNCTION__, __LINE__)

#define CHECK_NODE(tkn, node)  if (!(node)) \
                                    PRINT_ERROR(tkn)
#define SS(tkn) SkipSpaces(tkn)

const size_t MAX_EXPR_LENGTH = 128;

// err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

void SkipSpaces(Tokenizer * tkn);

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn);

bool IsOperation(const Tokenizer * tkn);

treeNode_t * GetG(Tokenizer * tkn);

treeNode_t * GetE(Tokenizer * tkn);
treeNode_t * GetT(Tokenizer * tkn);
treeNode_t * GetD(Tokenizer * tkn);
treeNode_t * GetP(Tokenizer * tkn);
treeNode_t * GetV(Tokenizer * tkn);
treeNode_t * GetF(Tokenizer * tkn);
treeNode_t * GetN(Tokenizer * tkn);

void PrintSyntaxError(Tokenizer * tkn, const char * file,
                          const char * function, int line);

err_t TokenizerCtor(Tokenizer * tkn, const char * source);
err_t TokenizerDtor(Tokenizer * tkn);

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(newTree);
    ASSERT(table);

    Tokenizer tkn = {.buffer = buffer, .cursor = 0, .max_size = strlen(*buffer), .table = table};

    treeNode_t * result = GetG(&tkn);
    SS(&tkn);
    CHECK_NODE(&tkn, result);

    *newTree = result;

    return ERR_OK;
}

void SkipSpaces(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    while (isspace(**tkn->buffer)) {
        if (tkn->cursor > tkn->max_size)
            PRINT_ERROR(tkn);

        ++(*tkn->buffer);
        ++tkn->cursor;
    }
}

treeNode_t * GetG(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * result = GetE(tkn);
    CHECK_NODE(tkn, result);

    if (**tkn->buffer != FIN_SYM) {
        PRINT_ERROR(tkn);
    }

    ++(*tkn->buffer);
    ++tkn->cursor;
    return result;
}

treeNode_t * GetE(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * val = GetT(tkn);

    while (**tkn->buffer == '+' ||
           **tkn->buffer == '-') {

        int op = **tkn->buffer;
        ++(*tkn->buffer);
        ++tkn->cursor;

        treeNode_t * val2 = GetT(tkn);

        if (op == '+')
            val = CREATE_ADD(val, val2);
        else
            val = CREATE_SUB(val, val2);
    }

    CHECK_NODE(tkn, val);

    return val;
}

treeNode_t * GetN(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    constValue_t val = 0;
    bool negative = false;

    if (**tkn->buffer == '-') {
        negative = true;
        ++(*tkn->buffer);
        ++tkn->cursor;
    }

    while ('0' <= **tkn->buffer && **tkn->buffer <= '9') {

        val = val * 10 + **tkn->buffer - '0';
        ++(*tkn->buffer);
        ++tkn->cursor;
    }

    if (negative)
        val *= -1;

    return CreateNode(NODE_CONST, MakeConstValue(val));
}

treeNode_t * GetP(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    if (**tkn->buffer == '(') {

        ++(*tkn->buffer);
        ++tkn->cursor;
        treeNode_t * val = GetE(tkn);
        if (!val)
            PRINT_ERROR(tkn);

        if (**tkn->buffer != ')')
            PRINT_ERROR(tkn);

        ++(*tkn->buffer);
        ++tkn->cursor;
        return val;
    }

    if (isdigit(**tkn->buffer))
        return GetN(tkn);

    if (IsOperation(tkn))
        return GetF(tkn);

    return GetV(tkn);
}

treeNode_t * GetF(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    operValue_t id  = OP_NONE;
    size_t oper_len = 0;

    if (FindOperationId(&id, tkn) != ERR_OK)
        PRINT_ERROR(tkn);

    if (id == OP_NONE)
        PRINT_ERROR(tkn);

    oper_len = OPERATIONS[id].length;

    const Operation * oper = GetOperationInfo(id);
    if (!oper) return NULL;
    if (oper->nArgs != 1)
        // Maths functions with 2 args not supported
        PRINT_ERROR(tkn);

    (*tkn->buffer) += oper_len;
    tkn->cursor    += oper_len;

    if (**tkn->buffer != '(')
        PRINT_ERROR(tkn);

    ++(*tkn->buffer);
    ++(tkn->cursor);

    treeNode_t * argument = GetE(tkn);
    CHECK_NODE(tkn, argument);

    treeNode_t * func = CreateNode(NODE_OP, MakeOperValue(id));
    CHECK_NODE(tkn, func);
    if (AttachLeft(func, argument) != ERR_OK)
        return NULL;

    if (**tkn->buffer != ')')
        PRINT_ERROR(tkn);

    ++(*tkn->buffer);
    return func;
}

treeNode_t * GetV(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);

    char * var_name = NULL;
    int offset = 0;

    int count = sscanf(*tkn->buffer, "%m[A-Za-z_0-9] %n", &var_name, &offset);
    if (count != 1)
        PRINT_ERROR(tkn);

    *tkn->buffer += offset;
    tkn->cursor  += offset;

    varId_t newId = 0;
    if (RegisterVariable(tkn->table, var_name, &newId) != ERR_OK)
        PRINT_ERROR(tkn);

    return CreateNode(NODE_VAR, MakeVariableValue(newId));
}

treeNode_t * GetD(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * val = GetP(tkn);

    if (**tkn->buffer == '^') {

        ++(*tkn->buffer);
        ++tkn->cursor;
        treeNode_t * exponent = GetP(tkn);
        if (!exponent) PRINT_ERROR(tkn);

        val = CREATE_DEG(val, exponent);
    }

    return val;
}

treeNode_t * GetT(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);
    treeNode_t * val = GetD(tkn);
    SS(tkn);

    while (**tkn->buffer == '*' ||
           **tkn->buffer == '/') {

        int op = **tkn->buffer;
        ++(*tkn->buffer);
        ++tkn->cursor;

        SS(tkn);
        treeNode_t * val2 = GetD(tkn);
        SS(tkn);

        if (op == '*')
            val = CREATE_MUL(val, val2);
        else {
            if (val2->type == NODE_CONST && val2->value.constVal == 0)
                PRINT_ERROR(tkn); // Math Error
            val = CREATE_DIV(val, val2);
        }
    }

    CHECK_NODE(tkn, val);

    return val;
}

bool IsOperation(const Tokenizer * tkn) {

    ASSERT(tkn);

    for (size_t i = 0; i < OP_COUNT; i++) {
        if (strncmp(*tkn->buffer, OPERATIONS[i].name, OPERATIONS[i].length) == 0) {
            return true;
        }
    }

    return false;
}

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn) {

    ASSERT(id);
    ASSERT(tkn);

    for (size_t i = 0; i < OP_COUNT; i++) {
        if (strncmp(*tkn->buffer, OPERATIONS[i].name, OPERATIONS[i].length) == 0) {
            
            operValue_t new_id = GetOperationId(OPERATIONS[i].name, OPERATIONS[i].length);
            if (new_id == OP_NONE) return ERR_FIND_OBJECT;

            *id = new_id;
            return ERR_OK;
        }
    }

    return ERR_FIND_OBJECT;
}

void PrintSyntaxError(Tokenizer * tkn, const char * file,
                      const char * function, int line) {

    ASSERT(tkn);

    fprintf(stderr, BOLD_RED);
    fprintf(stderr, "In %s:%d (%s): \nSyntax error!!!\n", file, line, function);
    fprintf(stderr, "%s\n", *tkn->buffer - tkn->cursor);

    for (size_t i = 0; i < tkn->cursor; i++)
        fprintf(stderr, "~");

    fprintf(stderr, "^~~~~~~~~~~~\n");
    fprintf(stderr, RESET);
    abort();
}