//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PARSER_H
#define IFJ25_COMPILER_PARSER_H
#include "types/expression-tree.h"
#include "types/list.h"

typedef struct parser {
    ListPtr ast;
    ListPtr tokens;
} Parser, *ParserPtr;

/* --- Function prototypes --- */

ParserPtr init_parser();

int parse(ParserPtr parser);

void parser_destroy(ParserPtr parser);

#endif //IFJ25_COMPILER_PARSER_H