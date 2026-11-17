#include "include/diff.h"

const char * FILE_DATABASE = "default.txt";

int main(int argc, const char * argv[]) {

    const char * readFrom = FILE_DATABASE;
    const char * writeTo = NULL;
    err_t argvStat = ArgvParser(argc, argv, &readFrom, &writeTo);
    if (argvStat != ERR_OK) {
        printf("Use flags: --database <input.txt> --output <output.txt> if it is needed");
        return argvStat;
    }

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = RestoreTree(writeTo, &tree);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        return 1;
    }

    FILE * htmlStream = NULL;
    err_t htmlStat = PrepareHTML(&htmlStream);
    IS_STAT_OK(htmlStat);

    err_t dumpStat = TreeDump(htmlStream, tree.ficPointer);
    if (dumpStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF TREE DUMP\n");
        fclose(htmlStream);
        return dumpStat;
    }

    int closeStat = fclose(htmlStream);
    if (closeStat != 0) return ERR_FILEWRITE;

    TreeDtor(&tree);

}