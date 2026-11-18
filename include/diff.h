#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"

#include <getopt.h>

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------
err_t ArgvParser(int argc, char * argv[], const char ** readFrom, const char ** writeTo);

enum NODE_TYPES GetOperatorType(const char * operBuffer);

err_t GetConstValue(const char * operBuffer, constValue_t * newValue);
err_t GetVarValue(const char * operBuffer, varValue_t * newValue);
err_t GetOperValue(const char * operBuffer, operValue_t * newValue);

#endif
