//
// Created by filipv on 07.11.25.
//

#include <stdlib.h>

#include "parser-token.h"
#include "error_codes.h"
#include "expression-tree.h"

static ParserTokenPtr parser_token_init(const ParserTokenType type, void* data) {
    ParserTokenPtr item = malloc(sizeof(ParserToken));
    if (item == nullptr)
        exit(INTERNAL_ERROR);

    item->type = type;

    switch (type) {
        case STACK_ITEM_TERMINAL:
            item->data.token = (TokenPtr)data;
            break;
        case STACK_ITEM_NON_TERMINAL:
            item->data.expr = (ExpressionTreePtr)data;
            break;
        default:
            item->data.token = nullptr;
            break;
    }

    return item;
}

ParserTokenPtr parser_token_init_terminal(const ParserTokenType type, TokenPtr data) {
    return parser_token_init(type, data);
}

ParserTokenPtr parser_token_init_non_terminal(const ParserTokenType type, ExpressionTreePtr data) {
    return parser_token_init(type, data);
}

ParserTokenPtr parser_token_init_handle() {
    return parser_token_init(STACK_ITEM_HANDLE, nullptr);
}
ParserTokenPtr parser_token_init_bottom() {
    return parser_token_init(STACK_ITEM_BOTTOM, nullptr);
}


void parser_token_destroy(ParserTokenPtr item) {
    if (item == nullptr) return;

    if (item->type == STACK_ITEM_NON_TERMINAL)
        expression_tree_destroy(item->data.expr);
    else if (item->type == STACK_ITEM_TERMINAL)
        token_destroy(item->data.token);

    free(item);
}
