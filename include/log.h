#ifndef LOG_H
#define LOG_H

#include "tree.h"

#ifdef _LOGGING
#define DIF_LOGGING(stream, node, table) (PrintDifLogInfo(stream, node, table, __FILE__, __LINE__, __PRETTY_FUNCTION__))
#define HTML_MESSAGE(stream, format, ...) (fprintf(stream, "<h3>" format "</h3>\n", ##__VA_ARGS__))

#else 
#define DIF_LOGGING(stream, node, table) (void)0
#define HTML_MESSAGE(stream, format, ...) (void)0
#endif

void PrintDifLogInfo(FILE * logStream, const treeNode_t * node, const VarTable * table,
                     const char * file, int line, const char * func);

void PrintLogMessage(FILE * logStream);
#endif // LOG_H