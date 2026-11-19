#include "include/diff.h"

/*
ROAD MAP:

0. Architecture
1. struct, enum with operation types and variables
2. Function NewNode and DLS
3. Graphical dump
4. .tex dump (logging)
5. Reading
6. Diff + _DL, _DR
7. Dump a tree with differential
*/

const char * FILE_DATABASE = "default.txt";

int main(int argc, char * argv[]) {

    const char * readFrom = FILE_DATABASE;
    const char * writeTo = NULL;
    err_t argvStat = ArgvParser(argc, argv, &readFrom, &writeTo);
    if (argvStat != ERR_OK) {
        printf("Use flags: --database <input.txt> --output <output.txt> if it is needed");
        return argvStat;
    }

    err_t diffStat = StartDifferentiator(readFrom, writeTo);
    if (diffStat != ERR_OK) {
        printf(RED "Error of getting a derivative...\n" RESET);
        PRINT_DEBUG(YELLOW "Error code: %d\n" RESET, diffStat);
    }
}
