#include "../include/plot.h"
#include "../include/report.h"
#include "../include/file_io.h"

static const size_t MAX_PATH_LEN = 1024;

static err_t WriteTempFormula(const char * file_path, const treeNode_t * root,
                              const varTable_t * table);

err_t CreatePlotImage(const DiffContext * ctx, const treeNode_t * derivative,
                      const treeNode_t * tailor,
                      const char * picture_name) {

    ASSERT(ctx);
    ASSERT(derivative);
    ASSERT(picture_name);

    char formula_path[MAX_PATH_LEN]    = "";
    char derivative_path[MAX_PATH_LEN] = "";

    IS_ERR_OK(GetCacheFile("formula.txt", formula_path, MAX_PATH_LEN));
    IS_ERR_OK(GetCacheFile("derivative.txt", derivative_path, MAX_PATH_LEN));

    err_t formulaStat = WriteTempFormula(formula_path, ctx->sourceRoot, ctx->table);
    IS_ERR_OK(formulaStat);
    err_t derivativeStat = WriteTempFormula(derivative_path, derivative, ctx->table);
    IS_ERR_OK(derivativeStat);

    char tailor_arg[MAX_SYS_MESSAGE] = "";
    if (tailor) {
        char tailor_path[MAX_PATH_LEN] = "";
        IS_ERR_OK(GetCacheFile("tailor.txt", tailor_path, MAX_PATH_LEN));

        err_t tailorStat = WriteTempFormula(tailor_path, tailor, ctx->table);
        IS_ERR_OK(tailorStat);

        int printStat = snprintf(tailor_arg, sizeof(tailor_arg), "--tailor \"%s\"", tailor_path);
        if (printStat < 0 || printStat >= sizeof(tailor_arg)) return ERR_SNPRINTF;
    }

    const char * diff_var = GetVarName(ctx->diffId, ctx->table);

    char tangent_arg[MAX_SYS_MESSAGE] = "";
    if (ctx->drawTangent) {
        int printStat = snprintf(tangent_arg, sizeof(tangent_arg), "--tang=%lg", ctx->tangentPoint);
        if (printStat < 0 || printStat >= sizeof(tangent_arg)) return ERR_SNPRINTF;
    }

    char buffer[MAX_SYS_MESSAGE] = "";
    int printStat = snprintf(buffer, sizeof(buffer),
                            "python \"src/%s\" \"%s\" \"%s\" \"%s\" --diffvar \"%s\" %s %s %s",
                             PYTHON_PLOT_SCRIPT,
                             picture_name,
                             formula_path,
                             derivative_path,
                             (diff_var != NULL) ? diff_var : "x",
                             (ctx->drawGraph)   ? "--graph" : "",
                             tangent_arg,
                             tailor_arg);
    if (printStat < 0 || printStat >= sizeof(buffer)) return ERR_SNPRINTF;
    if (system(buffer) != 0) return ERR_SYSTEM;

    return ERR_OK;
};

static err_t WriteTempFormula(const char * file_path, const treeNode_t * root,
                              const varTable_t * table) {

    ASSERT(file_path);
    ASSERT(root);
    ASSERT(table);

    FILE * formula_src = fopen(file_path, "w");
    if (!formula_src) return ERR_DRAW;

    WriteTexFormula(formula_src, root, table);

    const bool write_failed = ferror(formula_src) != 0;
    if (fclose(formula_src) != 0 || write_failed) return ERR_FILEWRITE;

    return ERR_OK;
}

err_t GetCacheFile(const char * filename, char * new_path, const size_t max_len) {

    ASSERT(filename);
    ASSERT(new_path);
    
    int stat = snprintf(new_path, max_len, "%s/%s", CACHE_FOLDER, filename);
    if (stat < 0 || stat >= max_len) return ERR_FILEWRITE;

    return ERR_OK;
}
