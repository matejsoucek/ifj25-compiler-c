//
// Created by filipv on 07.11.25.
//

#include <stdlib.h>

#include "parser-token.h"
#include "error_codes.h"
#include "expression-tree.h"

ParserTokenPtr parser_token_init(const ParserTokenType type, void* data) {
    ParserTokenPtr item = malloc(sizeof(ParserToken));
    if (item == nullptr)
        exit(INTERNAL_ERROR);

    item->type = type;

    if (type == STACK_ITEM_TERMINAL)
        item->data.token = (TokenPtr)data;
    else if (type == STACK_ITEM_NON_TERMINAL)
        item->data.expr = (ExpressionTreePtr)data;
    else
        item->data.token = nullptr;

    return item;
}

void parser_token_destroy(ParserTokenPtr item) {
    if (item == nullptr) return;

    if (item->type == STACK_ITEM_NON_TERMINAL)
        expression_tree_destroy(item->data.expr);
    else if (item->type == STACK_ITEM_TERMINAL)
        token_destroy(item->data.token);

    free(item);
}
