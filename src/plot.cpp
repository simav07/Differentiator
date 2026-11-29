#include "../include/plot.h"
#include "../include/report.h"
#include "../include/file_io.h"

static const size_t MAX_PATH_LEN = 256;

static err_t WriteTempFormula(const char * tmp_filename,
                              const DiffContext * ctx);

err_t CreatePlotImage(const DiffContext * ctx, const char * picture_name) {

    ASSERT(ctx);
    ASSERT(picture_name);
    // if (!ctx->drawGraph) return ERR_DRAW; !!!!!!!!!!!!
    
    const char * tmp_file = "formula.txt";
    
    char tmp_file_path[MAX_PATH_LEN] = "";
    IS_ERR_OK(GetCacheFile(tmp_file, tmp_file_path, MAX_PATH_LEN));

    IS_ERR_OK(WriteTempFormula(tmp_file_path, ctx));

    // char buffer[MAX_SYS_MESSAGE] = "";
    // snprintf(buffer, MAX_SYS_MESSAGE, 
    //                 "python %s %s %s %s %s",
    //                  PYTHON_PLOT_SCRIPT, picture_name, tmp_file_path,
    //                  (ctx->drawGraph)   ? "--graph" : "",
    //                  (ctx->drawTangent) ? "--tang" : "");
// 
    // system(buffer);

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