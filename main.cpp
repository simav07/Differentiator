#include "include/diff.h"

// TODO: flag --compileTex for compilation pdf after the ending of program

const char * FILE_DATABASE = "default.txt";

int main(const int argc, char * argv[]) {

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

    return 0;
}
