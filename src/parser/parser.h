//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PARSER_H
#define IFJ25_COMPILER_PARSER_H

typedef struct parser {
    // AbstractSyntaxTree *ast;
    // DoubleLinkedList *tokens;
} Parser;

/* --- Function prototypes --- */

int init_parser(Parser *parser);

int parse();


#endif //IFJ25_COMPILER_PARSER_H