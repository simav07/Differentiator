#include "include/diff.h"
#include "include/report.h"
#include "include/errors.h"
#include "include/debug.h"
#include "include/plot.h"

#include "direct.h"

// TODO: dump with tablet of variables

static err_t MakeCacheFolder(const char * folder_name) {

    ASSERT(folder_name);

    if (_mkdir(folder_name) != 0 && errno != EEXIST) return ERR_CACHE;

    return ERR_OK;
}

int main(const int argc, char * argv[]) {

    CmdArguments args = {FILE_DATABASE, DEFAULT_OUTPUT, "x", false, false, 0};

    err_t argvStat = ArgvParser(argc, argv, &args);
    if (argvStat != ERR_OK) {
        printf(CMD_HELP_INFO);
        return argvStat;
    }
    IS_ERR_OK(MakeCacheFolder(CACHE_FOLDER));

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

    err_t restoreStat = LoadTree(args.database, &tree, &var_table);
    if (restoreStat != ERR_OK) {
        PRINT_DEBUG("ERROR OF RESTORE\n");
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return ERR_RESTORE;
    }

    err_t findStat = FindVarId(args.diffName, &var_table, &diffId);
    if (findStat != ERR_OK) {
        fprintf(stderr, "Unknown differentiation variable: %s\n", args.diffName);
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
    err_t ctxStat = DiffContextCtor(&ctx, &tree, &args, diffId, &var_table);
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

    // TODO: pictureName into DiffCtor and CreatePlotImage into WriteDifReport ^
    const char * pictureName = "test_picture.png";
    
    err_t plotStat = ERR_OK;
    if (diffStat == ERR_OK) {
        plotStat = CreatePlotImage(&ctx, diffTree.ficPointer->left, pictureName);
        if (plotStat == ERR_OK)
            plotStat = WriteTexPlot(ctx.reportStream, pictureName);
    }
        
    DiffContextDtor(&ctx);
    TreeDtor(&tree);
    TreeDtor(&diffTree);
    DestroyVarTable(&var_table);
    
    if (diffStat != ERR_OK) return ERR_DERIVATIVE;
    if (plotStat != ERR_OK) return plotStat;
        
    IS_ERR_OK(CompilePdfTex(TEX_REPORT_FOLDER, args.reportFile));

    // TODO: compile pdf into folder
    // system("pdflatex -interaction=nonstopmode -halt-on-error -output-directory=%s %s", PDF_REPORT_FOLDER, reportStream);

    // TODO: NEW FUNCTION

    // constValue_t result = 0;
    // IS_ERR_OK(ComputeNode(diffTree.ficPointer->left, &result));
    // printf("Result: %lg\n", result);

    return 0;
}
