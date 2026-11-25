#include "../include/variables.h"

static const char * const VAR_NAMES[VAR_COUNT] {
    "x",
    "y",
    "z",
};

static struct Variable DIF_VARIABLES[VAR_COUNT] {

    {.id = ID_X, .name = VAR_NAMES[ID_X], .value = 0},
    {.id = ID_Y, .name = VAR_NAMES[ID_Y], .value = 0},
    {.id = ID_Z, .name = VAR_NAMES[ID_Z], .value = 0},

};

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
