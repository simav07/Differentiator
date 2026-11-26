#include "../include/variables.h"

static const char * const VAR_NAMES[VAR_COUNT] {
    "x",
    "y",
    "z",
};

static struct Variable DIF_VARIABLES[VAR_COUNT] {

    {.id = ID_X, .name = VAR_NAMES[ID_X], .value = 0}, // .used = true; ??
    {.id = ID_Y, .name = VAR_NAMES[ID_Y], .value = 0},
    {.id = ID_Z, .name = VAR_NAMES[ID_Z], .value = 0},

};

// Считать откуда то значения переменных и распределить
//   их в массиве used_variables[VAR_COUNT] по своим ID.

// Инициализировать в CreateVarTable(const char * used_variables) 
//   массив структур по соответствующим ID. Возвратить varTable_t

/*

struct newVariable {

    const char * name;
    constValue_t value;

};

err_t ReadVariables()

}

*/

err_t CreateVariableTable(varTable_t * newTable /*size_t count */) {

    ASSERT(newTable);

    Variable * varTable = (Variable *)calloc(VAR_COUNT, sizeof(Variable));
    // if (!varTable) return ERR_;

    /*
    
    Variable * varTable = (Variable *)calloc(VAR_COUNT, sizeof(Variable));
    if (!varTable) return ERR_CALLOC;

    for (size_t i = 0; i < var_count; i++) {
    
        char buffer[MAXVAR] = "";
        char * str = fgets(buffer, MAXVAR, stdin);
        if (!str) {
            free(varTable);
            return ERR_INPUT;
        }
        
        char * varName = NULL;
        constValue_t value = 0;
        int checkIndex = 0;
        int count = sscanf(buffer, "%ms %d %n", varName, &value, &checkIndex);
        
        if (count != 2 || count < 0 || buffer[checkIndex] != '\n') {
            free(varTable);
            free(varName);
        }

        varTable[i]->.name = varName;
        varTable[i].
    }

    */

}

err_t GetVarValue(varId_t id, constValue_t * value) {

    ASSERT(value);

    if ((unsigned int)id >= (unsigned int)VAR_COUNT) return ERR_VALUE;

    *value = DIF_VARIABLES[id].value;

    return ERR_OK;
}

err_t SetVarValue(varId_t id, constValue_t newValue) {

    if ((unsigned int)id >= (unsigned int)VAR_COUNT) return ERR_VALUE;

    DIF_VARIABLES[id].value = newValue;

    return ERR_OK;
}

err_t FindVarId(const char * name, varId_t * id) {

    ASSERT(name);
    ASSERT(id);

    for (int i = 0; i < VAR_COUNT; i++) {
        if (strcmp(name, DIF_VARIABLES[i].name) == 0) {
            *id = DIF_VARIABLES[i].id;
            return ERR_OK;
        }
    }

    return ERR_VALUE;
}

const char * GetVarName(varId_t id) {

    if (id >= VAR_COUNT) return NULL;

    return DIF_VARIABLES[id].name;
}

bool IsIdPossible(varId_t id) {

    return (id >= 0 && id < VAR_COUNT);

}
