//
// Created by filipv on 27.10.25.
//

#include "precedence_analysis.h"
#include "parser.h"
#include "types/parser-token.h"

static int token_to_table_index(TokenPtr token) {
    if (token == nullptr) return IDX_DOLLAR;

    switch (token->type) {
        // valid keywords are: "is", "null", "STRING" and "NUM"
        case TT_KEYWORD:
            switch (token->Data.keyword) {
                case KT_NULL:
                case KT_STRING:
                case KT_NUM:
                    return IDX_ID;
                case KT_IS:
                    return IDX_IS;
                default:
                    return IDX_DOLLAR;
            }

        // symbol can be either '(' or ')'
        case TT_SYMBOL:
            switch (token->Data.symbol) {
                case ST_LPAREN:
                    return IDX_LPAREN;
                case ST_RPAREN:
                    return IDX_RPAREN;
                default:
                    return IDX_DOLLAR;
            }

        // identifiers and literals (terminals)
        case TT_ID:
        case TT_INT_FLOAT_LITERAL:
        case TT_STRING_LITERAL:
            return IDX_ID;

        case TT_OPERATOR:
            switch (token->Data.operator_type) {
                case OT_MULTIPLY:
                case OT_DIVIDE:
                    return IDX_MUL_DIV;

                case OT_PLUS:
                case OT_MINUS:
                    return IDX_PLUS_MINUS;

                case OT_LESS:
                case OT_LESS_EQUAL:
                case OT_GREATER:
                case OT_GREATER_EQUAL:
                    return IDX_REL;

                case OT_EQUAL:
                case OT_NOT_EQUAL:
                    return IDX_EQ;

                default:
                    return IDX_DOLLAR;
            }

        default:
            return IDX_DOLLAR;
    }
}

int reduce_expression(Parser *parser) {
    // to prevent unused param warning until implemented
    (void)parser;
    return 0;
}

ExpressionTreePtr parse_expression(Parser *parser) {
    // to prevent unused param warning until implemented
    (void)parser;
    return nullptr;
}