//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_TOKEN_H
#define IFJ25_COMPILER_TOKEN_H

/* --- Type definitions --- */

typedef enum {
    TT_KEYWORD,
    TT_ID,

    TT_INT_LITERAL,
    TT_INT_FLOAT_LITERAL,
    TT_CHAR_LITERAL,
    TT_STRING_LITERAL,

    TT_SYMBOL,
    TT_OPERATOR,
} TokenType;

typedef enum {
    KT_CLASS,
    KT_IF,
    KT_ELSE,
    KT_WHILE,
    KT_NULL,
    KT_VAR,
    KT_RETURN,
    KT_BREAK,
    KT_IFJ,
    KT_IMPORT,
    KT_STATIC,
    KT_FOR,
    KT_NUM,
    KT_STRING
} KeywordType;

typedef enum {
    OT_IS,
    OT_PLUS,
    OT_MINUS,
    OT_MULTIPLY,
    OT_DIVIDE,
    OT_ASSIGN,
    OT_PLUS_ASSIGN,
    OT_MINUS_ASSIGN,
    OT_EQUAL,
    OT_NOT_EQUAL,
    OT_LESS,
    OT_LESS_EQUAL,
    OT_GREATER,
    OT_GREATER_EQUAL,
} OperatorType;

typedef enum {
    ST_LEFT_BRACKET,
    ST_RIGHT_BRACKET,
} SymbolType;


/**
 * @struct Token
 * @brief Represents a basic data structure for handling tokens within a system.
 */
typedef struct Token {
    TokenType type;
    unsigned int line;

    /**
     * @union Data
     * @brief Represents a union for storing different types of token values.
     */
    union {
        SymbolType symbol;
        OperatorType operator_type;
        KeywordType keyword;
        char *str_value;
        char *id_value;
        double num_value;
    } Data;
} Token;

/* --- Function prototypes --- */

int token_init(Token *token);
void token_free(Token *token);

#endif //IFJ25_COMPILER_TOKEN_H