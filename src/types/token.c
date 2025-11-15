//
// Created by filipv on 27.10.25.
//
#include "token.h"

#include <stdlib.h>
#include <string.h>

// Helper function to safely copy strings.
static char* duplicate_string(const char *value) {
    if (value == nullptr) {
        return nullptr;
    }

    char *new_str = malloc(strlen(value) + 1);
    if (new_str == nullptr) {
        return nullptr;
    }

    strcpy(new_str, value);
    return new_str;
}

TokenPtr token_init_string(const unsigned int line, const char *value) {
    Token *token = malloc(sizeof(Token));
    if (token==nullptr) return nullptr;

    token->type = TT_STRING_LITERAL;
    token->line = line;
    token->Data.str_value = duplicate_string(value);
    if (token->Data.str_value == nullptr) {
        free(token);
        return nullptr;
    }

    return token;
}

TokenPtr token_init_id(const unsigned int line, const char *value) {
    Token *token = malloc(sizeof(Token));
    if (token==nullptr) return nullptr;

    token->type = TT_ID;
    token->line = line;
    token->Data.str_value = duplicate_string(value);
    if (token->Data.str_value == nullptr) {
        free(token);
        return nullptr;
    }

    return token;
}

TokenPtr token_init_int_literal(const unsigned int line, const long long value) {
    Token *token = malloc(sizeof(Token));
    if (token == nullptr) return nullptr;

    token->type = TT_INT_LITERAL;
    token->line = line;
    token->Data.num_value = value;

    return token;
}

TokenPtr token_init_float_literal(const unsigned int line, const double value) {
    Token *token = malloc(sizeof(Token));
    if (token == nullptr) return nullptr;

    token->type = TT_FLOAT_LITERAL;
    token->line = line;
    token->Data.num_value = value;

    return token;
}


TokenPtr token_init_keyword(const unsigned int line, const KeywordType keyword) {
    Token *token = malloc(sizeof(Token));
    if (token == nullptr) return nullptr;

    token->type = TT_KEYWORD;
    token->line = line;
    token->Data.keyword = keyword;

    return token;
}

TokenPtr token_init_operator(const unsigned int line, const OperatorType op) {
    Token *token = malloc(sizeof(Token));
    if (token == nullptr) return nullptr;

    token->type = TT_OPERATOR;
    token->line = line;
    token->Data.operator_type = op;

    return token;
}

TokenPtr token_init_symbol(const unsigned int line, const SymbolType sym) {
    Token *token = malloc(sizeof(Token));
    if (token == nullptr) return nullptr;

    token->type = TT_SYMBOL;
    token->line = line;
    token->Data.symbol = sym;

    return token;
}

void token_destroy(Token *token) {
    if (token == nullptr) {
        return;
    }

    // free the data held by the token
    switch (token->type) {
        case TT_ID:
        case TT_STRING_LITERAL:
            free(token->Data.str_value);
            break;

        default:
            break;
    }

    free(token);
}