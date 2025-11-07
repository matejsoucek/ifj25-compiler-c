//
// Created by filipv on 06.11.25.
//

#include "parser.h"
#include "error_codes.h"

#include <stdlib.h>

ParserPtr init_parser() {
    ParserPtr parser = (ParserPtr) malloc(sizeof(Parser));
    list_init(&parser->tokens, DLL_TYPE_TOKEN);
    list_init(&parser->ast, DLL_TYPE_EXPRESSION_TREE);

    if (parser != nullptr)
        return parser;

    return nullptr;
}

void parser_destroy(ParserPtr parser) {
    if (parser == nullptr) return;

    list_free(parser->ast);
    list_free(parser->tokens);

    free(parser);
}