#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "errors.h"

struct Report {
    FILE * stream;
    const char * graphFolder;
    size_t step;    
};

err_t ReportOpen(FILE ** reportStream,
                 const char * filename);

err_t ReportClose(FILE * reportStream);

#endif