//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_TOKEN_H
#define IFJ25_COMPILER_TOKEN_H

/* --- Type definitions --- */

typedef enum {
    TT_KEYWORD,
    TT_ID,
    TT_EOF,

    TT_INT_LITERAL,
    TT_INT_FLOAT_LITERAL,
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
    ST_LPAREN,         // (
    ST_RPAREN,         // )
    ST_LBRACE,         // {
    ST_RBRACE,         // }
    ST_COMMA,          // ,
    ST_DOT,            // .
} SymbolType;

/**
 * @struct Token
 * @brief represents a basic data structure for handling tokens within a system
 */
typedef struct Token {
    TokenType type;
    unsigned int line;

    /**
     * @union Data
     * @brief represents a union for storing different types of token values
     */
    union {
        SymbolType symbol;
        OperatorType operator_type;
        KeywordType keyword;
        char *str_value; // stores either string literal or var name
        double num_value;
    } Data;
} Token, *TokenPtr;

/* --- Function prototypes --- */

/**
 * @brief Initializes a Token with a number value
 */
TokenPtr token_init_number(unsigned int line, double value);

/**
 * @brief Initializes a Token with a string literal
 * @note This function copies the string
 */
TokenPtr token_init_string(unsigned int line, const char *value);

/**
 * @brief Initializes a Token with an identifier
 * @note This function copies the string
 */
TokenPtr token_init_id(unsigned int line, const char *value);

/**
 * @brief Initializes a Token with a keyword.
 */
TokenPtr token_init_keyword(unsigned int line, KeywordType keyword);

/**
 * @brief Initializes a Token with an operator.
 */
TokenPtr token_init_operator(unsigned int line, OperatorType op);

/**
 * @brief Initializes a Token with a symbol.
 */
TokenPtr token_init_symbol(unsigned int line, SymbolType sym);

/**
 * @brief Frees any dynamic memory held by the Token (e.g., strings).
 */
void token_destroy(Token *token);

#endif //IFJ25_COMPILER_TOKEN_H