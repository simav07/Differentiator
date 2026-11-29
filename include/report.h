#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "errors.h"
#include "tree.h"

#define BEGIN_EQUATION(stream) fprintf(stream, "\\begin{equation*}\n\\adjustbox" \
                                                  "{max width=\\linewidth}{$\\displaystyle ")
#define END_EQUATION(stream)   fprintf(stream, "$}\n\\end{equation*}\n")

struct Report {
    FILE * stream;
    const char * graphFolder;
    size_t step;    
};

void BeginReportStep(FILE * reportStream, const treeNode_t * source, const VarTable * table);
void EndReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative, const VarTable * table);

void WriteTexFormula(FILE * texStream, const treeNode_t * node, const VarTable * table);

void PrintInfix(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintDiv(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintDeg(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintLn (FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintFunc(FILE * texStream, const treeNode_t * node, const VarTable * table);

void WriteTexTitle(FILE * texStream, const char * message);
void ReportStep(FILE * reportStream, const treeNode_t * source,
                 const treeNode_t * derivative, const VarTable * table);

err_t WriteTexPlot(FILE * texStream, const char * plot_name);
err_t InsertTexImage(FILE * stream, const char * path);

// err_t InsertGraphReport(FILE * stream, DiffContext * ctx, const char * graphName);

err_t ReportOpen(FILE ** reportStream,
                 const char * filename);

err_t ReportClose(FILE * reportStream);

#endif
