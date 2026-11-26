#ifndef VAR_H
#define VAR_H

#include "tree.h"

typedef struct VarTable varTable_t;


enum VarId {

    ID_X,
    ID_Y,
    ID_Z,

    VAR_COUNT,
};


struct Variable {

    varId_t id;
    const char * name;
    constValue_t value;

};

struct VarTable {
    Variable * variables;
    size_t size;
    size_t capacity;
};

err_t GetVarValue(varId_t id, constValue_t * value);
err_t SetVarValue(varId_t id, constValue_t newValue);
err_t FindVarId(const char * name, varId_t * id);
const char * GetVarName(varId_t id);

bool IsIdPossible(varId_t id);

#endif
