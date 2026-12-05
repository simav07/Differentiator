#include "../include/report.h"
#include "../include/diff.h"
#include "../include/tailor.h"
#include "../include/tree_io.h"
#include "../include/operations.h"
#include "../include/plot.h"

#include <direct.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

// TODO: Источники в конце

static const char * const MAIN_TITLE = "Дифференцировать нельзя помиловать";

static const char * const MAIN_SUBSECTION = "Трактат о расчленении математических выражений \\\\"
                                            "и их последующем разложении в ряд Тейлора";

static const char * const REPORT_SOURCE_PLACE = "Долгопрудный, 2026";

static const char * const MIPT_LOGO_PATH  = "pictures/logo/mipt_logo.png";
static const char * const FRKT_LOGO_PATH  = "pictures/logo/frkt_logo.png";
static const char * const WORD_CLOUD_PATH = "pictures/phrases.png";

static bool IsPriority(const treeNode_t * node);
static bool MaySkipReport(const treeNode_t * node);
static void PrintDescription(FILE * reportStream, const treeNode_t * node);
static void PrintTexLeaf(FILE * texStream, const treeNode_t * node, const varTable_t * table);

static err_t GetFilePath(const char * folder, const char * name,
                         char * path, size_t length);

static const size_t MAX_PATH = 512;

static void WriteTitlePage(FILE * texStream);
static void WriteContentLabel(FILE * texStream);

static void WriteReportSources(FILE * report);

err_t WriteDifReport(DiffContext * ctx, binTree * result) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(result->ficPointer);

    FILE * report = ctx->reportStream;

    WriteTitlePage(report);
    WriteContentLabel(report);

    // TODO: Introduction

    WriteTexTitle(report, "Дифференцировать, нельзя помиловать.");

    BEGIN_EQUATION((report));
    WriteTexFormula(report, ctx->sourceRoot, ctx->table);
    END_EQUATION(report);

    IS_ERR_OK(Differentiate(ctx, result));

    IS_ERR_OK(OptimizeExpression(result->ficPointer->left, ctx));

    WriteTexSubsection(report, "Отсюда очевидно, что получается выражение:");

    BEGIN_EQUATION(report);
    BEGIN_BOXED_EQUATION(report);
    WriteTexFormula(report, result->ficPointer->left, ctx->table);
    END_BOXED_EQUATION(report);
    END_EQUATION(report);

    binTree tailor_tree = {};
    err_t tailorStat = WriteTailorExpression(report, ctx, &tailor_tree);
    if (tailorStat != ERR_OK) {
        TreeDtor(&tailor_tree);
        return tailorStat;
    }

    const treeNode_t * tailor = tailor_tree.ficPointer ? tailor_tree.ficPointer->left : NULL;
    err_t plotStat = WriteTexPlot(ctx, result, tailor);
    TreeDtor(&tailor_tree);
    IS_ERR_OK(plotStat);

    WriteReportSources(report);

    return ERR_OK;
}

err_t WriteTailorExpression(FILE * report, const DiffContext * ctx, binTree * tailor_tree) {

    ASSERT(report);
    ASSERT(ctx);
    ASSERT(tailor_tree);

    if (!ctx->tailor) return ERR_OK;

    WriteTexTitle(report, "Тейлор, мы все разложили");
    WRITE_TEX_MESSAGE(report, "Воспользуемся более изощренным способом издевательства над функцией - "
                              "разложим её в ряд Тейлора в окрестности точки $x_0 = %lg$",
                              ctx->tangentPoint);

    WRITE_TEX_MESSAGE(report, "Используя следующую формулу, внимательный читатель "
                              "с легкостью восстановит ход рассуждений.");
    BEGIN_EQUATION(report);
    fprintf(report, TAILOR_FORMULA_TEX);
    END_EQUATION(report);

    WriteTexMessage(report, "Займемся разложением исходного выражения:");
    
    BEGIN_EQUATION(report);
    WriteTexFormula(report, ctx->sourceRoot, ctx->table);
    END_EQUATION(report);

    #ifdef FUN_REPORT
    WriteTexMessage(report, "Для не столь внимательного читателя все же приведу "
                            "ход вычислений.");
    #endif // FUN_REPORT

    const size_t order = 5;
    IS_ERR_OK(TreeCtor(tailor_tree));
    IS_ERR_OK(GetTailorExpression(ctx, order, tailor_tree));

    WriteTexSubsection(report, "Полученное разложение: ");

    BEGIN_EQUATION(report);
    BEGIN_BOXED_EQUATION(report);
    WriteTexFormula(report, tailor_tree->ficPointer->left, ctx->table);
    if (ctx->tangentPoint == 0)
        fprintf(report, "+o(x^{%zu})", order);
    else
        fprintf(report, "+o((x%+lg)^{%zu})", -ctx->tangentPoint, order);
    END_BOXED_EQUATION(report);
    END_EQUATION(report);

    return ERR_OK;
}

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

void PrintExp(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    fprintf(texStream, "\\mathrm{e}^{");
    WriteTexFormula(texStream, node->left, table);
    fprintf(texStream, "}");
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

    if (!*filename) return ERR_FILEOPEN;

    char reportPath[MAX_PATH] = "";
    IS_ERR_OK(GetFilePath(TEX_REPORT_FOLDER, filename, reportPath, MAX_PATH));
    if (_mkdir(TEX_REPORT_FOLDER) != 0 && errno != EEXIST) return ERR_FILEOPEN;

    FILE * newStream = fopen(reportPath, "w");
    if (newStream == NULL) return ERR_FILEOPEN;

    if (fprintf(newStream, "\\documentclass{article}\n"
                           "\\usepackage[a4paper,margin=20mm]{geometry}\n"
                           "\\usepackage[utf8]{inputenc}\n"
                           "\\usepackage[T2A]{fontenc}\n"
                           "\\usepackage[russian]{babel}\n"
                           "\\usepackage{amsmath}\n"
                           "\\usepackage{adjustbox}\n"
                           "\\usepackage{tocloft}\n"
                           "\\renewcommand{\\cfttoctitlefont}{\\hfill\\Large\\bfseries}\n"
                           "\\renewcommand{\\cftaftertoctitle}{\\hspace*{\\fill}}\n"
                           "\\setlength{\\cftaftertoctitleskip}{16pt}\n"
                           "\\setlength{\\cftbeforesecskip}{6pt}\n"
                           "\\renewcommand{\\cftsecleader}{\\cftdotfill{\\cftdotsep}}\n"
                           "\\setcounter{tocdepth}{1}\n"
                           "\\begin{document}\n") < 0) {
        fclose(newStream);
        return ERR_FILEWRITE;
    }

    *reportStream = newStream;

    return ERR_OK;
}

static void WriteTitlePage(FILE * texStream) {

    ASSERT(texStream);

    fprintf(texStream, "\\begin{titlepage}\n"
                       "\\centering\n"
                       "\\noindent\n");
    
    fprintf(texStream,
                "\\includegraphics[width=0.3\\linewidth]{%s}\n",
                 MIPT_LOGO_PATH);
    
    fprintf(texStream, "\\hfill\n");

    fprintf(texStream,
                "\\includegraphics[width=0.3\\linewidth]{%s}\n",
                 FRKT_LOGO_PATH);

    fprintf(texStream,
                      "\n\\vspace{3cm}\n"
                      "{\\Huge\\bfseries %s\\par}\n"
                      "\\vspace{1.5cm}\n"
                      "\\textit{%s}\n" // subtitle
                      "\n\\vspace{1.5cm}",
                      MAIN_TITLE, MAIN_SUBSECTION);

    InsertTexImage(texStream, WORD_CLOUD_PATH);

    fprintf(texStream, "\\vfill\n"
                       "%s\n", REPORT_SOURCE_PLACE);

    fprintf(texStream, "\\end{titlepage}\n"
                       "\\newpage");
}

static void WriteContentLabel(FILE * texStream) {

    ASSERT(texStream);

    fprintf(texStream, "\\vspace*{1.5cm}\n");
    fprintf(texStream, "\\tableofcontents\n");
    fprintf(texStream, "\\newpage\n");
}

static void PrintTexLeaf(FILE * texStream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(texStream);
    ASSERT(node);

    if (node->type == NODE_VAR) {
        const char * name = GetVarName(node->value.varVal, table);
        if (!name) name = "INVALID_VAR";
        fprintf(texStream, "%s", name);
        return;
    }

    char number[32] = "";
    snprintf(number, sizeof(number), "%lg", node->value.constVal);

    char * exponent = strchr(number, 'e');
    if (exponent) {
        *exponent = '\0';
        fprintf(texStream, "(%s\\cdot 10^{%d})", number, atoi(exponent + 1));
        return;
    }

    const bool negative = node->value.constVal < 0;
    if (negative) fprintf(texStream, "(");
    fprintf(texStream, "%s", number);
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

    fprintf(reportStream, "Полученная производная:\n");

    BEGIN_EQUATION(reportStream);
    WriteTexFormula(reportStream, derivative, table);
    END_EQUATION(reportStream);

}

void ReportStep(const DiffContext * ctx, const treeNode_t * source,
                const treeNode_t * derivative) {

    ASSERT(ctx);
    ASSERT(derivative);

    BeginReportStep(ctx->reportStream, source, ctx->table);
    EndReportStep(ctx->reportStream, source, derivative, ctx->table);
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

    fprintf(texStream, "\\section{%s}\n", message);
}

void WriteTexSubsection(FILE * texStream, const char * message) {

    ASSERT(texStream);
    ASSERT(message);

    fprintf(texStream, "\\subsection*{%s}\n", message);
}

void WriteTexMessage(FILE * texStream, const char * message) {

    ASSERT(texStream);
    ASSERT(message);

    fprintf(texStream, "\n\n%s\n\n", message);
}

err_t WriteTexPlot(const DiffContext * ctx, const binTree * result,
                   const treeNode_t * tailor) {

    ASSERT(ctx);
    ASSERT(result);
    ASSERT(result->ficPointer);
    if (!ctx->drawGraph) return ERR_OK;

    NEWPAGE(ctx->reportStream);
    WriteTexTitle(ctx->reportStream, "График исходного выражения.");
    WriteTexMessage(ctx->reportStream, 
                        "Наконец построим график исходной функции. Как легко видеть, функция "
                        "ведёт себя именно так, как показано на графике. Внимательному читателю "
                        "предлагается убедиться в этом самостоятельно: достаточно выбрать произвольное "
                        "$x$, вычислить $f(x)$ и повторить процедуру для всех остальных $x$. \\\\ "
                        "Проведём также касательную. Её наклон, как нетрудно заметить, равен производной, "
                        "которую мы без всякого труда вычисляли на предыдущих страницах.");

    const char * plot_name = "plot.png";
    
    IS_ERR_OK(CreatePlotImage(ctx, result->ficPointer->left, tailor, plot_name));

    char plot_path[MAX_PATH] = "";
    IS_ERR_OK(GetFilePath(PLOTS_FOLDER, plot_name, plot_path, MAX_PATH));
    
    IS_ERR_OK(InsertTexImage(ctx->reportStream, plot_path));

    return ERR_OK;
}

static void WriteReportSources(FILE * report) {
    
    ASSERT(report);

    fprintf(report, "\\newpage");
    WriteTexTitle(report, "Источники");

    BEGIN_ENUMERATE(report);
    ITEM(report);
    fprintf(report, "Простенькие предложения Людмилы Николаевны.\n");
    ITEM(report);
    fprintf(report, "Collective mind, также известный как КР.\n");
    ITEM(report);
    fprintf(report, "\"Примеры и контрпримеры в курсе математического анализа\" "
                    "- by unknown принимающий на коллоквиуме.");
    ITEM(report);
    fprintf(report, "\"Тайлера здесь нет.\"");
    END_ENUMERATE(report);
}

static err_t GetFilePath(const char * folder, const char * name,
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

err_t CompilePdfTex(const char * source_folder, const char * filename) {

    char path[MAX_PATH] = "";
    IS_ERR_OK(GetFilePath(source_folder, filename, path, MAX_PATH));

    char buffer[MAX_SYS_MESSAGE] = "";
    int val = snprintf(buffer, MAX_SYS_MESSAGE, "pdflatex -interaction=nonstopmode -halt-on-error"
                                                " -output-directory=%s %s", PDF_REPORT_FOLDER, path);

    if (val < 0 || val > MAX_SYS_MESSAGE) return ERR_SNPRINTF;

    int sys_stat = system(buffer);
    if (sys_stat != 0) return ERR_COMPILE_TEX;

    return ERR_OK;
}
