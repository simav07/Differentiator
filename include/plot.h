#ifndef PLOT_H
#define PLOT_H

#include "diff.h"

const char * const PYTHON_PLOT_SCRIPT = "make_graph.py";

err_t CreatePlotImage(const DiffContext * ctx, const char * picture_name);

err_t GetCacheFile(const char * filename, char * new_path, const size_t max_len);

#endif // PLOT_H