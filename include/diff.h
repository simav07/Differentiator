#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"

#include <getopt.h>

err_t ArgvParser(int argc, const char * argv[], const char ** readFrom, const char ** writeTo);

#endif