#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"

#include <getopt.h>

enum TYPES {
    OP,
    VAR,
    CONST,
};

enum OPER {
    ADD,
    SUB,
    MUL,
};

struct difNode_t {
    enum TYPES type;
    double value; // FIXME: union
    difNode_t * left;
    difNode_t * right;
    difNode_t * parent;
};

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------
err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo);

#endif