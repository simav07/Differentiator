#include "../include/report.h"
#include "../include/tree_io.h"
#include "../include/operations.h"

static bool IsPriority(const treeNode_t * node);
static bool MaySkipReport(const treeNode_t * node);
static void PrintDescription(FILE * reportStream, const treeNode_t * node);
static void PrintTexLeaf(FILE * texStream, const treeNode_t * node);

// ------------------------------------------------------------
//   Printing rules
// ------------------------------------------------------------

#define PRINT_RULE(name, command) \
    void Print ##name (FILE * texStream, const treeNode_t * node) {   \
        ASSERT(texStream);                           \
        ASSERT(node);                                \
                                                     \
        fprintf(texStream, "\\" command "{");        \
                                                     \
        WriteTexFormula(texStream, node->left);      \
        fprintf(texStream, "}{");                    \
        WriteTexFormula(texStream, node->right);     \
        fprintf(texStream, "}");                     \
        return;                                      \
    }

PRINT_RULE(Div, "frac");

void PrintInfix(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    const bool isPriority = IsPriority(node);

    fprintf(texStream, "{");
    
    if (!isPriority) fprintf(texStream, "(");

    if (node->left) WriteTexFormula(texStream, node->left);
    
    PrintNodeValue(texStream, node);

    if (node->right) WriteTexFormula(texStream, node->right);

    if (!isPriority) fprintf(texStream, ")");

    fprintf(texStream, "}");

}

/*
void PrintDiv(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "\\frac{");

    WriteTexFormula(texStream, node->left);
    fprintf(texStream, "}{");
    WriteTexFormula(texStream, node->right);
    fprintf(texStream, "}");
    return;
}
*/
/*
static void PrintDivTex(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "\\frac{");

    WriteTexFormula(texStream, node->left);
    fprintf(texStream, "}{");
    WriteTexFormula(texStream, node->right);
    fprintf(texStream, "}");
    return;
} */

err_t ReportOpen(FILE ** reportStream,
                 const char * filename) {

    ASSERT(reportStream);
    ASSERT(filename);

    FILE * newStream = fopen(filename, "w");
    if (newStream == NULL) return ERR_FILEOPEN;

    if (fprintf(newStream, "\\documentclass{article}\n"
                           "\\usepackage[utf8]{inputenc}\n"
                           "\\usepackage[T2A]{fontenc}\n"
                           "\\usepackage[russian]{babel}\n"
                           "\\usepackage{amsmath}\n"
                           "\\begin{document}\n") < 0) {
        fclose(newStream);
        return ERR_FILEWRITE;
    }

    *reportStream = newStream;

    return ERR_OK;
}

static void PrintTexLeaf(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    const bool negative = node->type == NODE_CONST && node->value.constVal < 0;
    if (negative) fprintf(texStream, "(");
    PrintNodeValue(texStream, node);
    if (negative) fprintf(texStream, ")");
}

void WriteTexFormula(FILE * texStream, const treeNode_t * node) {

    ASSERT(texStream);
    ASSERT(node);

    if (node->type == NODE_CONST || node->type == NODE_VAR) {
        PrintTexLeaf(texStream, node);
        return;
    }
    if (node->type != NODE_OP) return;

    const OperationInfo * operInfo = GetOperationInfo(node->value.opVal);
    if (!operInfo || !operInfo->texRule) return;

    operInfo->texRule(texStream, node);

    /*
    // TODO: add functions for Dump like PrintDivTex()
    if (node->type == NODE_OP) {
        switch (node->value.opVal) {

            case (OP_DIV): PrintDivTex(texStream, node); return;

            default: break;
        }
    }

    const bool isPriority = IsPriority(node);

    fprintf(texStream, "{");
    
    if (!isPriority) fprintf(texStream, "(");

    if (node->left) WriteTexFormula(texStream, node->left);
    
    PrintNodeValue(texStream, node);

    if (node->right) WriteTexFormula(texStream, node->right);

    if (!isPriority) fprintf(texStream, ")");

    fprintf(texStream, "}"); */
}

static bool IsPriority(const treeNode_t * node) {

    ASSERT(node);
    if (!node->parent ||
        node->parent->isFictitious) return true;
    if (node->type != NODE_OP)      return true;

    const OperationInfo * nodeOperInfo = GetOperationInfo(node->value.opVal);
    if (!nodeOperInfo) return true;
    const OperationInfo * parOperInfo  = GetOperationInfo(node->parent->value.opVal);
    if (!parOperInfo) return true;

    uint8_t parentPriority = parOperInfo->priority;
    uint8_t nodePriority   = nodeOperInfo->priority;

    if (nodePriority > parentPriority) return false;

    if (nodePriority == parentPriority &&
        node->parent->right == node &&
        (node->parent->value.opVal == OP_SUB ||
         node->parent->value.opVal == OP_DIV))  return false;

    return true;
}

err_t ReportClose(FILE * reportStream) {

    if (!reportStream) return ERR_OK;

    err_t status = ERR_OK;
    if (fprintf(reportStream, "\\end{document}\n") < 0) status = ERR_FILEWRITE;
    if (fclose(reportStream) != 0)                      status = ERR_FILEWRITE;

    return status;
}

void BeginReportStep(FILE * reportStream, const treeNode_t * source) {

    ASSERT(reportStream);
    ASSERT(source);

    if (MaySkipReport(source)) return;

    PrintDescription(reportStream, source);

    fprintf(reportStream, "\nИсходное выражение:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, source);
    fprintf(reportStream, "\n\\end{equation*}\n");

}

void EndReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative) {

    ASSERT(reportStream);
    ASSERT(source);
    ASSERT(derivative);

    if (MaySkipReport(source)) return;

    fprintf(reportStream, "Полученная производная:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, derivative);
    fprintf(reportStream, "\n\\end{equation*}\n");

}

void ReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative) {

    ASSERT(reportStream);
    ASSERT(source);
    ASSERT(derivative);

    if (MaySkipReport(source)) return;

    PrintDescription(reportStream, source);

    fprintf(reportStream, "\nИсходное выражение:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, source);
    fprintf(reportStream, "\n\\end{equation*}\n");

    fprintf(reportStream, "Полученная производная:\n");

    fprintf(reportStream, "\\begin{equation*}\n");
    WriteTexFormula(reportStream, derivative);
    fprintf(reportStream, "\n\\end{equation*}\n");
}

static bool MaySkipReport(const treeNode_t * node) {

    ASSERT(node);

    if (node->type == NODE_CONST || node->type == NODE_VAR) return true;

    return false;
}

static void PrintDescription(FILE * reportStream, const treeNode_t * node) {

    ASSERT(reportStream);
    ASSERT(node);

    enum NODE_TYPES type = node->type;
    treeElem_t value     = node->value;
    if (type != NODE_OP) return;

    const OperationInfo * operInfo = GetOperationInfo(value.opVal);
    if (!operInfo) {
        fprintf(reportStream, "Хз что за операция\n");
        return;
    }
    
    fprintf(reportStream, "%s", operInfo->comment);

}
