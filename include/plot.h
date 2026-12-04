#ifndef PLOT_H
#define PLOT_H

#include "diff.h"

const char * const PLOTS_FOLDER       = "plots";
const char * const PYTHON_PLOT_SCRIPT = "make_plot.py";

err_t CreatePlotImage(const DiffContext * ctx, const treeNode_t * derivative,
                      const treeNode_t * tailor,
                      const char * picture_name);

err_t GetCacheFile(const char * filename, char * new_path, const size_t max_len);

#endif // PLOT_H
