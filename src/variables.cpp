#include "../include/variables.h"

static const size_t DEFAULT_SIZE = 8;

static const constValue_t VAR_POISON = NAN;

/*
static const char * const VAR_NAMES[VAR_COUNT] {
    "x",
    "y",
    "z",
};
*/
/*
static struct Variable DIF_VARIABLES[VAR_COUNT] {

    {.id = ID_X, .name = VAR_NAMES[ID_X], .value = 0}, // .used = true; ??
    {.id = ID_Y, .name = VAR_NAMES[ID_Y], .value = 0},
    {.id = ID_Z, .name = VAR_NAMES[ID_Z], .value = 0},

}; */
/*



*/

err_t CreateVarTable(varTable_t * new_table) {

    ASSERT(new_table);

    Variable * var_array = (Variable *)calloc(DEFAULT_SIZE, sizeof(Variable));
    if (!var_array) return ERR_CREATE_TABLE;

    *new_table = {.variables = var_array, .size = 0, .capacity = DEFAULT_SIZE};

    return ERR_OK;
}

void DestroyVarTable(varTable_t * table) {

    if (!table) return;

    for (size_t i = 0; i < table->size; i++) {
        free(table->variables[i].name);
    }
    free(table->variables);
    *table = {};
}

err_t RegisterVariable(varTable_t * table, const char * name, varId_t * id) {

    ASSERT(table);
    ASSERT(table->variables);
    // VarTableVerify();

    if (FindVarId(name, table, id) == ERR_OK) return ERR_OK;

    if (table->size == table->capacity) {
        if (table->capacity > SIZE_MAX / sizeof(Variable) / 2) return ERR_MEMORY;
        size_t capacity = table->capacity * 2;
        Variable * variables = (Variable *)realloc(table->variables, capacity * sizeof(Variable));
        if (!variables) return ERR_MEMORY;

        table->variables = variables;
        table->capacity = capacity;
    }

    char * nameCopy = strdup(name);
    if (!nameCopy) return ERR_MEMORY;

    table->variables[table->size] = {nameCopy, 0};
    *id = table->size;
    table->size++;

    return ERR_OK;
}

err_t GetVarValue(const varId_t id, const varTable_t * table, constValue_t * value) {

    ASSERT(value);
    ASSERT(table);
    ASSERT(table->variables);

    if (!IsIdPossible(id, table)) return ERR_VALUE;

    *value = table->variables[id].value;

    return ERR_OK;
}

err_t SetVarValue(const varId_t id, const varTable_t * table, constValue_t newValue) {

    ASSERT(table);
    ASSERT(table->variables);

    if (!IsIdPossible(id, table)) return ERR_VALUE;

    table->variables[id].value = newValue;

    return ERR_OK;
}

err_t FindVarId(const char * name, const varTable_t * table, varId_t * id) {

    ASSERT(name);
    ASSERT(table);
    ASSERT(table->variables);
    ASSERT(id);

    // VarTableVerify();

    for (size_t i = 0; i < table->size; i++) {
        if (strcmp(name, table->variables[i].name) == 0) {
            *id = i;
            return ERR_OK;
        }
    }

    return ERR_VALUE;
}

const char * GetVarName(const varId_t id, const varTable_t * table) {

    ASSERT(table);
    ASSERT(table->variables);

    if (!IsIdPossible(id, table)) return NULL;

    return table->variables[id].name;
}

bool IsIdPossible(const varId_t id, const varTable_t * table) {

    ASSERT(table);

    return id >= 0 && (size_t)id < table->size;

}
