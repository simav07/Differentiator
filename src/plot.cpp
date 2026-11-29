#include "../include/plot.h"
#include "../include/report.h"
#include "../include/file_io.h"

static const size_t MAX_PATH_LEN = 1024;

static err_t WriteTempFormula(const char * tmp_filename,
                              const DiffContext * ctx);

err_t CreatePlotImage(const DiffContext * ctx, const char * picture_name) {

    ASSERT(ctx);
    ASSERT(picture_name);
    
    const char * tmp_file = "formula.txt";
    
    char tmp_file_path[MAX_PATH_LEN] = "";
    IS_ERR_OK(GetCacheFile(tmp_file, tmp_file_path, MAX_PATH_LEN));

    IS_ERR_OK(WriteTempFormula(tmp_file_path, ctx));

    const char * diff_var = GetVarName(ctx->diffId, ctx->table);

    char buffer[MAX_SYS_MESSAGE] = "";
    int printStat = snprintf(buffer, sizeof(buffer),
                            "python \"src/%s\" \"%s\" \"%s\" --diffvar \"%s\" %s %s",
                             PYTHON_PLOT_SCRIPT,
                             picture_name,
                             tmp_file_path,
                             (diff_var != NULL) ? diff_var : "x",
                             (ctx->drawGraph)   ? "--graph" : "",
                             (ctx->drawTangent) ? "--tang" : "");
    if (printStat < 0 || (size_t)printStat >= sizeof(buffer)) return ERR_SNPRINTF;
    if (system(buffer) != 0) return ERR_SYSTEM;

    return ERR_OK;
};

static err_t WriteTempFormula(const char * tmp_file_path,
                              const DiffContext * ctx) {

    ASSERT(tmp_file_path);
    ASSERT(ctx);

    FILE * formula_src = fopen(tmp_file_path, "w");
    if (!formula_src) return ERR_DRAW;

    WriteTexFormula(formula_src, ctx->sourceRoot, ctx->table);

    fclose(formula_src);

    return ERR_OK;
}

err_t GetCacheFile(const char * filename, char * new_path, const size_t max_len) {

    ASSERT(filename);
    ASSERT(new_path);
    
    int stat = snprintf(new_path, max_len, "%s/%s", CACHE_FOLDER, filename);
    if (stat < 0 || stat >= max_len) return ERR_FILEWRITE;

    return ERR_OK;
}
