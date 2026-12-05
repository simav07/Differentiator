#ifndef PARSER_H
#define PARSER_H

struct Tokenizer {
    const char ** buffer;
    size_t cursor;
    size_t max_size;

    varTable_t * table;
};

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

#endif // PARSER_H