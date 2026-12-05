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

#include "ctype.h"
#include "../include/diff.h"
#include "../include/variables.h"
#include "../include/operations.h"

struct OperParams {
    const char * name;
    size_t length;
};

static const OperParams OPERATIONS[OP_COUNT] = {
                                            {"ln", 2}, {"+", 1}, {"-", 1}, {"*", 1}, {"/", 1}, 
                                            {"^", 1}, {"sin", 3}, {"cos", 3}, {"tg", 2}, {"ctg", 3},
                                            {"arcsin", 6}, {"arccos", 6}, {"arctg", 5}, {"exp", 3}
                                        };

#define CHECK_NODE(node)  if (!(node)) \
                            ASSERT(0) // TODO: check error

const size_t MAX_EXPR_LENGTH = 128;

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

treeNode_t * GetG(const char ** buffer);

treeNode_t * GetE(const char ** buffer);
treeNode_t * GetT(const char ** buffer);
treeNode_t * GetS(const char ** buffer);
treeNode_t * GetD(const char ** buffer);
treeNode_t * GetP(const char ** buffer);
treeNode_t * GetN(const char ** buffer);

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(parent);
    ASSERT(newTree);
    ASSERT(table);

    treeNode_t * result = GetG(buffer);

    *newTree = result;
}

treeNode_t * GetG(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    treeNode_t * result = GetE(buffer);
    CHECK_NODE(result);

    if (**buffer != '$') {
        printf("%c\n", **buffer);
        printf("%p\n", *buffer);
        ASSERT(0);
    }

    ++(*buffer);
    return result;
}

treeNode_t * GetE(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    treeNode_t * val = GetT(buffer);

    while (**buffer == '+' ||
           **buffer == '-') {

        int op = **buffer;
        ++(*buffer);

        treeNode_t * val2 = GetT(buffer);

        if (op == '+')
            val = CREATE_ADD(val, val2);
        else
            val = CREATE_SUB(val, val2);
    }

    CHECK_NODE(val);

    return val;
}

treeNode_t * GetN(const char ** buffer) {

    constValue_t val = 0;

    while ('0' <= **buffer && **buffer <= '9') {

        val = val * 10 + **buffer - '0';
        ++(*buffer);
    }

    return CreateNode(NODE_CONST, MakeConstValue(val));
}

treeNode_t * GetP(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    if (**buffer == '(') {

        ++(*buffer);
        treeNode_t * val = GetE(buffer);
        if (!val)
            // Error
            ASSERT(0);

        ASSERT(**buffer == ')');

        ++(*buffer);
        return val;
    }

    else if (isdigit(**buffer))
        return GetN(buffer);

    else
        // !!!!!!!!!!!!!!!!!!!!!!!!!
        return GetF(buffer);
}

treeNode_t * GetF(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    operValue_t id = GetOperationId(*buffer, OPERATIONS->length);
    if (id == OP_NONE) return NULL;

    const Operation * oper = GetOperationInfo(id);
    if (!oper) return NULL;

    // !!!!!!!!!!!!!!!!!!!!!!
    return NULL;
}

treeNode_t * GetS(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    while (**buffer == ' ') {
        ++(*buffer);
    }
    
    treeNode_t * val = GetD(buffer);
    if (!val)
        // ERROR
        ASSERT(0);

    while (**buffer == ' ')
        ++(*buffer);
    
    return val;
}

treeNode_t * GetD(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    treeNode_t * val = GetP(buffer);

    if (**buffer == '^') {

        ++(*buffer);
        treeNode_t * exponent = GetP(buffer);
        if (!exponent) ASSERT(0);

        val = CREATE_DEG(val, exponent);
    }

    return val;
}

treeNode_t * GetT(const char ** buffer) {

    ASSERT(buffer);
    ASSERT(*buffer);

    treeNode_t * val = GetS(buffer);

    while (**buffer == '*' ||
           **buffer == '/') {

        int op = **buffer;
        ++(*buffer);

        treeNode_t * val2 = GetS(buffer);

        if (op == '*')
            val = CREATE_MUL(val, val2);
        else {
            if (val2->type == NODE_CONST && val2->value.constVal == '0')
                ASSERT(0); // Math Error
            val = CREATE_DIV(val, val2);
        }
    }

    CHECK_NODE(val);

    return val;
}

bool IsOperation(const char * buffer) {

    ASSERT(buffer);

    for (size_t i = 0; i < OP_COUNT; i++) {
        if (strncmp(buffer, OPERATIONS[i].name, OPERATIONS[i].length) == 0) {
            return true;
        }
    }

    return false;
}