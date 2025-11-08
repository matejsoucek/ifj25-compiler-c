//
// Created by filipv on 07.11.25.
//

#ifndef IFJ25_COMPILER_PARSER_TOKEN_H
#define IFJ25_COMPILER_PARSER_TOKEN_H
#include "token.h"
#include "expression-tree.h"

/**
 * @enum Defines the types of items that can be on the parser stack.
 */
typedef enum {
    STACK_ITEM_TERMINAL,     // Token
    STACK_ITEM_NON_TERMINAL, // ExpressionTree
    STACK_ITEM_HANDLE,       // '<' marker
    STACK_ITEM_BOTTOM        // '$' marker
} ParserTokenType;

typedef struct {
    ParserTokenType type;
    union {
        TokenPtr token;
        ExpressionTreePtr expr;
    } data;
} ParserToken, *ParserTokenPtr;

/* --- Function prototypes --- */

ParserTokenPtr parser_token_init_terminal(ParserTokenType type, TokenPtr data);
ParserTokenPtr parser_token_init_non_terminal(ParserTokenType type, ExpressionTreePtr data);
ParserTokenPtr parser_token_init_handle();
ParserTokenPtr parser_token_init_bottom();

void parser_token_destroy(ParserTokenPtr item);

#endif //IFJ25_COMPILER_PARSER_TOKEN_H