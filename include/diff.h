#ifndef DIFF
#define DIFF

#include "tree.h"
#include "tree_io.h"
#include "tree_dump.h"
#include "file_io.h"
#include "operations.h"
#include "variables.h"
#include <getopt.h>

struct DiffContext {

    const treeNode_t * sourceRoot;
    binTree * tangent;

    varId_t diffId;
    const varTable_t * table;
    err_t   error;

    FILE * reportStream;
    FILE * logStream;
    bool drawGraph;
    bool drawTangent;
    constValue_t tangentPoint;
    bool tailor;
};

struct CmdArguments {

    const char * database;
    const char * reportFile;
    const char * diffName;
    bool drawGraph;
    bool drawTangent;
    constValue_t tangentPoint;
    bool tailor;
};

const char * const CACHE_FOLDER    = "cache";
const char * const FILE_DATABASE   = "default.txt";
const char * const DEFAULT_OUTPUT  = "report.tex";

const size_t MAX_SYS_MESSAGE = 512;

const char * const CMD_HELP_INFO = "Use flags: --database <input.txt>\n "
                                   "--output <output.tex>\n "
                                   "--diffvar <variable> if it is needed\n "
                                   "--graph if it is needed\n "
                                   "--tang <value> tangent point for diffvar\n "
                                   "--tailor\n";

// ---------------------------------------------------------------
// Functions
// ---------------------------------------------------------------

err_t DiffContextCtor(DiffContext * ctx, const binTree * tree,
                      const CmdArguments * args, varId_t diffId,
                      const varTable_t * table);
err_t DiffContextDtor(DiffContext * ctx);

// err_t WriteDifReport(DiffContext * ctx, binTree * result);

err_t Differentiate(const DiffContext * ctx, binTree * result);

struct treeNode_t * TakeDerivative(const treeNode_t * node, const DiffContext * ctx);

err_t OptimizeExpression(treeNode_t * node, const DiffContext * ctx);

bool FindDifVariable(const treeNode_t * node, varId_t diffId);

err_t ComputeNode(const varTable_t * table, const treeNode_t * node, constValue_t * result);

treeNode_t * MakeDifNode(enum NODE_TYPES type, treeElem_t value,
                         treeNode_t * left, treeNode_t * right,
                         const DiffContext * ctx);

err_t ArgvParser(int argc, char * argv[], CmdArguments * args);

// ----------------------------------------------------------
//   Differentiate functions
// ----------------------------------------------------------

treeNode_t * DiffAdd(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffSub(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffMul(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffDiv(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffPow(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffLn (const treeNode_t * node, const DiffContext * ctx);

treeNode_t * DiffSin   (const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffCos   (const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffTg    (const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffCtg   (const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffArcSin(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffArcCos(const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffArcTg (const treeNode_t * node, const DiffContext * ctx);
treeNode_t * DiffExp   (const treeNode_t * node, const DiffContext * ctx);

#endif
