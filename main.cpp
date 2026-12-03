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

    CmdArguments args = {FILE_DATABASE, DEFAULT_OUTPUT, "x", false, false, 0, false};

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

    // Hardcode ------------------------------
    varId_t diffId = 0;
    err_t registerStat = RegisterVariable(&var_table, "x", &diffId);
    if (registerStat != ERR_OK) {
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return registerStat;
    }
    varId_t eId = 0;
    err_t eStat = RegisterVariable(&var_table, "e", &eId);
    if (eStat == ERR_OK) eStat = SetVarValue(eId, &var_table, 2.72);
    if (eStat != ERR_OK) {
        TreeDtor(&tree);
        DestroyVarTable(&var_table);
        return eStat;
    }
    // ---------------------------------------
    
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
    
    DiffContextDtor(&ctx);
    TreeDtor(&tree);
    TreeDtor(&diffTree);
    DestroyVarTable(&var_table);
    
    if (diffStat != ERR_OK) return ERR_DERIVATIVE;

    IS_ERR_OK(CompilePdfTex(TEX_REPORT_FOLDER, args.reportFile));

    return 0;
}
