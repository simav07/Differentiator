#include "include/diff.h"

// TODO: flag --compileTex for compilation pdf after the ending of program
// TODO: create file "report.cpp" with ReportOpen, ReportClose, WriteTexFormula, CompileReport.

const char * PDF_REPORT_FOLDER = "pdf_report";

const char * FILE_DATABASE = "default.txt";

int main(const int argc, char * argv[]) {

    const char * readFrom = FILE_DATABASE;
    const char * writeTo = NULL;
    varId_t diffId = ID_X;

    err_t argvStat = ArgvParser(argc, argv, &readFrom, &writeTo, &diffId);
    if (argvStat != ERR_OK) {
        printf("Use flags: --database <input.txt> --output <output.txt> --diffvar <variable> if it is needed\n");
        return argvStat;
    }

    err_t diffStat = StartDifferentiator(readFrom, writeTo, diffId);
    if (diffStat != ERR_OK) {
        printf(RED "Error of getting a derivative...\n" RESET);
        PRINT_DEBUG(YELLOW "Error code: %d\n" RESET, diffStat);
    }

    // TODO: compile pdf into folder
    // system("pdflatex -interaction=nonstopmode -halt-on-error -output-directory=%s %s", PDF_REPORT_FOLDER, writeTo);

    return 0;
}