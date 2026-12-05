#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "errors.h"
#include "tree.h"

struct DiffContext;

#define BEGIN_EQUATION(stream) fprintf(stream, "\\begin{equation*}\n" \
                                               "\\adjustbox" \
                                               "{max width=\\linewidth}{$\\displaystyle ")
#define END_EQUATION(stream)   fprintf(stream, "$}\n\\end{equation*}\n")

#define BEGIN_BOXED_EQUATION(stream) fprintf(stream, "\\boxed{ ")
#define END_BOXED_EQUATION(stream)   fprintf(stream, "}")

#define BEGIN_ENUMERATE(stream) fprintf(stream, "\\begin{enumerate}\n")
#define ITEM(stream)            fprintf(stream, "\\item ")
#define END_ENUMERATE(stream)   fprintf(stream, "\\end{enumerate}\n")

#define NEWPAGE(stream) fprintf(stream, "\\newpage\n")

#define WRITE_TEX_MESSAGE(texStream, format, ...) fprintf(texStream,    \
                                                    "\\vspace{0.5cm}\n" \
                                                    "\n\n" format "\n\n", ##__VA_ARGS__)

struct Report {
    FILE * stream;
    const char * graphFolder;
    size_t step;    
};

const char * const TEX_REPORT_FOLDER = "tex_report";
const char * const PDF_REPORT_FOLDER = "pdf_report";

err_t WriteDifReport(DiffContext * ctx, binTree * result);
err_t WriteTailorExpression(FILE * report, const DiffContext * ctx, binTree * tailor_tree);

void BeginReportStep(FILE * reportStream, const treeNode_t * source, const VarTable * table);
void EndReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative, const VarTable * table);

void WriteTexFormula(FILE * texStream, const treeNode_t * node, const VarTable * table);
void WriteTexMessage(FILE * texStream, const char * message);

void PrintInfix(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintDiv(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintDeg(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintLn (FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintExp(FILE * texStream, const treeNode_t * node, const VarTable * table);
void PrintFunc(FILE * texStream, const treeNode_t * node, const VarTable * table);

void WriteTexTitle(FILE * texStream, const char * message);
void WriteTexSubsection(FILE * texStream, const char * message);

void ReportStep(const DiffContext * ctx, const treeNode_t * source,
                const treeNode_t * derivative);

err_t WriteTexPlot(const DiffContext * ctx, const binTree * result,
                   const treeNode_t * tailor);
err_t InsertTexImage(FILE * stream, const char * path);

err_t CompilePdfTex(const char * source_folder, const char * filename);

// err_t InsertGraphReport(FILE * stream, DiffContext * ctx, const char * graphName);

err_t ReportOpen(FILE ** reportStream,
                 const char * filename);

err_t ReportClose(FILE * reportStream);

#endif
