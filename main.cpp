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

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = RestoreTree(readFrom, &tree);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        return 1;
    }

    binTree diffTree = {};
    err_t diffStat   = TreeCtor(&diffTree);
    IS_STAT_OK(diffStat);

    treeNode_t * newDerivative = TakeDerivative(tree.ficPointer->left);
    if (!newDerivative) return 1;
    AttachLeft(diffTree.ficPointer, newDerivative);
    
    constValue_t result = 0;
    IS_STAT_OK(ComputeNode(diffTree.ficPointer->left, &result));
    printf("Result: %lg\n", result);

    FILE * htmlStream = NULL;
    err_t htmlStat = PrepareHTML(&htmlStream);
    if (htmlStat != ERR_OK) {
        TreeDtor(&tree);
        return htmlStat;
    }

    err_t dumpStat = TreeDump(htmlStream, tree.ficPointer);
    TreeDump(htmlStream, diffTree.ficPointer);
    if (dumpStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF TREE DUMP\n");
        fclose(htmlStream);
        TreeDtor(&tree);
        return dumpStat;
    }

    int closeStat = fclose(htmlStream);

    TreeDtor(&tree);
    if (closeStat != 0) return ERR_FILEWRITE;
}
