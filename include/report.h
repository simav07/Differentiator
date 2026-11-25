#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "errors.h"
#include "tree.h"

struct Report {
    FILE * stream;
    const char * graphFolder;
    size_t step;    
};

void BeginReportStep(FILE * reportStream, const treeNode_t * source);
void EndReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative);

void WriteTexFormula(FILE * texStream, const treeNode_t * node);

void PrintInfix(FILE * texStream, const treeNode_t * node);
void PrintDiv(FILE * texStream, const treeNode_t * node);

void ReportStep(FILE * reportStream, const treeNode_t * source,
                 const treeNode_t * derivative);

err_t ReportOpen(FILE ** reportStream,
                 const char * filename);

err_t ReportClose(FILE * reportStream);

#endif
