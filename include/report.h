#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "errors.h"

struct Report {
    FILE * stream;
    const char * graphFolder;
    size_t step;    
};

err_t ReportOpen(Report * report,
                 const char * filename,
                 const char * graphFolder);

err_t ReportClose(Report * report);

#endif