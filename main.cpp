#include "include/diff.h"
#include "include/report.h"

// TODO: flag --compileTex for compilation pdf after the ending of program
// TODO: dump with tablet of variables

const char * PDF_REPORT_FOLDER = "pdf_report";

int main(const int argc, char * argv[]) {

    const char * database = FILE_DATABASE;
    const char * reportFile = NULL;
    varId_t diffId = ID_X;

    err_t argvStat = ArgvParser(argc, argv, &database, &reportFile, &diffId);
    if (argvStat != ERR_OK) {
        printf("Use flags: --database <input.txt> --output <output.txt>"
               " --diffvar <variable> if it is needed\n");
        return argvStat;
    }

    binTree tree = {};
    err_t ctorStat  = TreeCtor(&tree);
    IS_STAT_OK(ctorStat);

    err_t restoreStat = LoadTree(database, &tree);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        return ERR_RESTORE;
    }

    binTree diffTree  = {};
    err_t difCtorStat = TreeCtor(&diffTree);
    IS_STAT_OK(difCtorStat);

    DiffContext ctx = {};
    err_t ctxStat = DiffContextCtor(&ctx, &tree, reportFile, diffId);
    if (ctxStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF DIF CTOR\n");
        TreeDtor(&tree);
        return ERR_DIF_CTOR;
    }

    err_t diffStat = Differentiate(&ctx);
    if (diffStat != ERR_OK) {
        printf(RED "Error of getting a derivative...\n" RESET);
        PRINT_DEBUG(YELLOW "Error code: %d\n" RESET, diffStat);
        return ERR_DERIVATIVE;
    }

    IS_STAT_OK(DiffContextDtor(&ctx));

    TreeDtor(&tree);
    TreeDtor(&diffTree);

    // TODO:
    // DiffContextDtor(&ctx);

    // TODO: compile pdf into folder
    // system("pdflatex -interaction=nonstopmode -halt-on-error -output-directory=%s %s", PDF_REPORT_FOLDER, reportStream);

    // TODO: NEW FUNCTION

    // constValue_t result = 0;
    // IS_STAT_OK(ComputeNode(diffTree.ficPointer->left, &result));
    // printf("Result: %lg\n", result);

    return 0;
}