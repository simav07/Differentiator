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
    char * name;
    constValue_t value;
};

struct VarTable {
    Variable * variables;
    size_t size;
    size_t capacity;
};

err_t CreateVarTable(varTable_t * new_table);
void DestroyVarTable(varTable_t * table);

err_t RegisterVariable(varTable_t * table, const char * name, varId_t * id);

err_t GetVarValue(const varId_t id, const varTable_t * table, constValue_t * value);
err_t SetVarValue(const varId_t id, const varTable_t * table, constValue_t value);
err_t FindVarId(const char * name, const varTable_t * table, varId_t * id);
const char * GetVarName(const varId_t id, const varTable_t * table);

bool IsIdPossible(const varId_t id, const varTable_t * table);

#endif // VAR_H
