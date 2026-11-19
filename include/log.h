#ifndef LOG_H
#define LOG_H

#include "tree.h"

#ifdef _LOGGING
#define DIF_LOGGING(stream, node) (PrintDifLogInfo(stream, node, __FILE__, __LINE__, __PRETTY_FUNCTION__))
#define HTML_MESSAGE(stream, format, ...) (fprintf(stream, "<h1>" format "</h1>\n", ##__VA_ARGS__))

#else
#define DIF_LOGGING(stream, node) (void)0
#define HTML_MESSAGE(stream, format, ...) (void)0
#endif

void PrintDifLogInfo(FILE * logStream, const treeNode_t * node,
                     const char * file, int line, const char * func);

void PrintLogMessage(FILE * logStream);
#endif