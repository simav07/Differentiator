#include "include/diff.h"
#include "include/report.h"
#include "include/errors.h"
#include "include/debug.h"

// TODO: flag --compileTex for compilation pdf after the ending of program
// TODO: dump with tablet of variables

const char * PDF_REPORT_FOLDER = "pdf_report";

int main(const int argc, char * argv[]) {

    const char * database = FILE_DATABASE;
    const char * reportFile = NULL;
    const char * diffName = "x";

    err_t argvStat = ArgvParser(argc, argv, &database, &reportFile, &diffName);
    if (argvStat != ERR_OK) {
        printf("Use flags: --database <input.txt> --output <output.txt>"
               " --diffvar <variable> if it is needed\n");
        return argvStat;
    }

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_ERR_OK(ctorStat);

    varTable_t var_table = {};
    err_t tableStat = CreateVarTable(&var_table);
    if (tableStat != ERR_OK) {
        TreeDtor(&tree);
        return tableStat;
    }

    varId_t diffId = 0;
    err_t registerStat = RegisterVariable(&var_table, "x", &diffId);
    if (registerStat != ERR_OK) {
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return registerStat;
    }

    err_t restoreStat = LoadTree(database, &tree, &var_table);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return ERR_RESTORE;
    }

    err_t findStat = FindVarId(diffName, &var_table, &diffId);
    if (findStat != ERR_OK) {
        fprintf(stderr, "Unknown differentiation variable: %s\n", diffName);
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return findStat;
    }

    binTree diffTree  = {};
    err_t difCtorStat = TreeCtor(&diffTree);
    if (difCtorStat != ERR_OK) {
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return difCtorStat;
    }

    DiffContext ctx = {};
    err_t ctxStat = DiffContextCtor(&ctx, &tree, reportFile, diffId, &var_table);
    if (ctxStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF DIF CTOR\n");
        TreeDtor(&tree);
        TreeDtor(&diffTree);
        DestroyVarTable(&var_table);
        return ERR_DIF_CTOR;
    }

    err_t diffStat = WriteDifReport(&ctx, &diffTree);
    if (diffStat != ERR_OK) {
        printf(RED "Error of getting a derivative...\n" RESET);
        PRINT_DEBUG(YELLOW "Error code: %d\n" RESET, diffStat);
    }

    err_t closeStat = DiffContextDtor(&ctx);

    TreeDtor(&tree);
    TreeDtor(&diffTree);
    DestroyVarTable(&var_table);

    if (diffStat != ERR_OK) return ERR_DERIVATIVE;
    IS_ERR_OK(closeStat);

    // TODO: compile pdf into folder
    // system("pdflatex -interaction=nonstopmode -halt-on-error -output-directory=%s %s", PDF_REPORT_FOLDER, reportStream);

    // TODO: NEW FUNCTION

    // constValue_t result = 0;
    // IS_ERR_OK(ComputeNode(diffTree.ficPointer->left, &result));
    // printf("Result: %lg\n", result);

    return 0;
}
