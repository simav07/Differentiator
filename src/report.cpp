#include "../include/report.h"
#include "../include/tree_io.h"
#include "../include/operations.h"
#include "../include/plot.h"

static bool IsPriority(const treeNode_t * node);
static bool MaySkipReport(const treeNode_t * node);
static void PrintDescription(FILE * reportStream, const treeNode_t * node);
static void PrintTexLeaf(FILE * texStream, const treeNode_t * node, const varTable_t * table);

static err_t GetPicturePath(const char * folder, const char * name,
                            char * path, size_t length);

static const size_t MAX_PATH = 512;
// ------------------------------------------------------------
//   Printing rules
// ------------------------------------------------------------

#define PRINT_RULE(name, command) \
    void Print ##name (FILE * texStream, const treeNode_t * node, const varTable_t * table) { \
        ASSERT(texStream);                           \
        ASSERT(node);                                \
                                                     \
        fprintf(texStream, "\\" command "{");        \
                                                     \
        WriteTexFormula(texStream, node->left, table);      \
        fprintf(texStream, "}{");                    \
        WriteTexFormula(texStream, node->right, table);     \
        fprintf(texStream, "}");                     \
        return;                                      \
    }

PRINT_RULE(Div, "frac");

void PrintDeg(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "{");
    const bool brackets = node->left->type == NODE_OP && IsPriority(node->left);
    if (brackets) fprintf(texStream, "(");
    WriteTexFormula(texStream, node->left, table);
    if (brackets) fprintf(texStream, ")");
    fprintf(texStream, "}^{");
    WriteTexFormula(texStream, node->right, table);
    fprintf(texStream, "}");
}

void PrintLn(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "\\ln(");
    WriteTexFormula(texStream, node->left, table);
    fprintf(texStream, ")");
}

void PrintFunc(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "\\operatorname{");
    PrintNodeValue(texStream, node, table);
    fprintf(texStream, "}(");
    WriteTexFormula(texStream, node->left, table);
    fprintf(texStream, ")");
}

void PrintInfix(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    const bool isPriority = IsPriority(node);

    fprintf(texStream, "{");
    
    if (!isPriority) fprintf(texStream, "(");

    if (node->left) WriteTexFormula(texStream, node->left, table);
    
    PrintNodeValue(texStream, node, table);

    if (node->right) WriteTexFormula(texStream, node->right, table);

    if (!isPriority) fprintf(texStream, ")");

    fprintf(texStream, "}");

}

err_t ReportOpen(FILE ** reportStream,
                 const char * filename) {

    ASSERT(reportStream);
    ASSERT(filename);

    FILE * newStream = fopen(filename, "w");
    if (newStream == NULL) return ERR_FILEOPEN;

    if (fprintf(newStream, "\\documentclass{article}\n"
                           "\\usepackage[a4paper,margin=20mm]{geometry}\n"
                           "\\usepackage[utf8]{inputenc}\n"
                           "\\usepackage[T2A]{fontenc}\n"
                           "\\usepackage[russian]{babel}\n"
                           "\\usepackage{amsmath}\n"
                           "\\usepackage{adjustbox}\n"
                           "\\begin{document}\n") < 0) {
        fclose(newStream);
        return ERR_FILEWRITE;
    }

    *reportStream = newStream;

    return ERR_OK;
}

static void PrintTexLeaf(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    if (node->type == NODE_VAR) {
        const char * name = GetVarName(node->value.varVal, table);
        if (!name) name = "INVALID_VAR";
        fprintf(texStream, "%s", name);
        /*
        for (const char * symbol = name; *symbol; symbol++) {
            if (*symbol == '_') fputc('\\', texStream);
            fputc(*symbol, texStream);
        } */
        return;
    }

    const bool negative = (node->type == NODE_CONST && node->value.constVal < 0);
    if (negative) fprintf(texStream, "(");
    PrintNodeValue(texStream, node, table);
    if (negative) fprintf(texStream, ")");
}

void WriteTexFormula(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    if (node->type == NODE_CONST || node->type == NODE_VAR) {
        PrintTexLeaf(texStream, node, table);
        return;
    }
    if (node->type != NODE_OP) return;

    const Operation * operInfo = GetOperationInfo(node->value.opVal);
    if (!operInfo || !operInfo->texRule) return;

    operInfo->texRule(texStream, node, table);
}

static bool IsPriority(const treeNode_t * node) {

    ASSERT(node);
    if (!node->parent ||
        node->parent->isFictitious) return true;
    if (node->type != NODE_OP)      return true;
    if (node->parent->value.opVal == OP_DEG && node->parent->right == node) return true;

    const Operation * nodeOperInfo = GetOperationInfo(node->value.opVal);
    if (!nodeOperInfo) return true;
    const Operation * parOperInfo  = GetOperationInfo(node->parent->value.opVal);
    if (!parOperInfo) return true;
    if (parOperInfo->nArgs == 1) return true;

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

void BeginReportStep(FILE * reportStream, const treeNode_t * source, const varTable_t * table) {

    ASSERT(reportStream);
    ASSERT(source);

    if (MaySkipReport(source)) return;

    PrintDescription(reportStream, source);

    fprintf(reportStream, "\nИсходное выражение:\n");

    BEGIN_EQUATION(reportStream);
    WriteTexFormula(reportStream, source, table);
    END_EQUATION(reportStream);
}

void EndReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative, const varTable_t * table) {

    ASSERT(reportStream);
    ASSERT(source);
    ASSERT(derivative);

    if (MaySkipReport(source)) return;

    // fprintf(reportStream, "Полученная производная:\n");

    fprintf(reportStream, "\\begin{equation*}\n\\adjustbox{max width=\\linewidth}{$\\displaystyle ");
    WriteTexFormula(reportStream, derivative, table);
    fprintf(reportStream, "$}\n\\end{equation*}\n");

}

void ReportStep(FILE * reportStream, const treeNode_t * source, const treeNode_t * derivative, const varTable_t * table) {

    ASSERT(reportStream);
    ASSERT(source);
    ASSERT(derivative);

    if (MaySkipReport(source)) return;

    PrintDescription(reportStream, source);

    fprintf(reportStream, "\nИсходное выражение:\n");

    fprintf(reportStream, "\\begin{equation*}\n\\adjustbox{max width=\\linewidth}{$\\displaystyle ");
    WriteTexFormula(reportStream, source, table);
    fprintf(reportStream, "$}\n\\end{equation*}\n");

    fprintf(reportStream, "Полученная производная:\n");

    fprintf(reportStream, "\\begin{equation*}\n\\adjustbox{max width=\\linewidth}{$\\displaystyle ");
    WriteTexFormula(reportStream, derivative, table);
    fprintf(reportStream, "$}\n\\end{equation*}\n");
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

    const Operation * operInfo = GetOperationInfo(value.opVal);
    if (!operInfo) {
        fprintf(reportStream, "Хз что за операция\n");
        return;
    }
    
    fprintf(reportStream, "%s", operInfo->comment);

}

void WriteTexTitle(FILE * texStream, const char * message) {

    ASSERT(texStream);
    ASSERT(message);

    fprintf(texStream, "\\section*{%s}\n", message);
}

err_t WriteTexPlot(FILE * texStream, const char * plot_name) {

    ASSERT(texStream);
    ASSERT(plot_name);

    char plot_path[MAX_PATH] = "";
    IS_ERR_OK(GetPicturePath(PLOTS_FOLDER, plot_name, plot_path, MAX_PATH));
    
    WriteTexTitle(texStream, "График исходного выражения");

    IS_ERR_OK(InsertTexImage(texStream, plot_path));

    return ERR_OK;
}

static err_t GetPicturePath(const char * folder, const char * name,
                            char * path, size_t length) {

    ASSERT(folder);
    ASSERT(name);
    ASSERT(path);

    int printStat = snprintf(path, length, "%s/%s", folder, name);
    if (printStat < 0 || (size_t)printStat >= length) return ERR_SNPRINTF;

    return ERR_OK;
}

err_t InsertTexImage(FILE * stream, const char * path) {

    ASSERT(stream);
    ASSERT(path);

    if (fprintf(stream,
                "\n\\begin{center}\n"
                "\\includegraphics[width=0.8\\linewidth]{%s}\n"
                "\\end{center}\n",
                path) < 0) {
        return ERR_FILEWRITE;
    }

    return ERR_OK;
}