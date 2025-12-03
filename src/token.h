//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_TOKEN_H
#define IFJ25_COMPILER_TOKEN_H

/* --- Type definitions --- */

typedef enum {
    TT_KEYWORD, // keywords like if, else, while, etc.
    TT_ID,      // identifiers (variable names, function names, etc.)
    TT_EOF,     // end of file
    TT_EOL,     // end of line

    TT_INT_LITERAL,         // integer literals
    TT_FLOAT_LITERAL,       // float literals
    TT_STRING_LITERAL,      // string literals
    TT_BOOLEAN,             // boolean literal

    TT_SYMBOL,              // symbols like parentheses, braces, commas, etc.
    TT_OPERATOR             // operators like +, -, *, /, etc.
} TokenType;

typedef enum {
    KT_CLASS,   // "class"
    KT_IF,      // "if"
    KT_ELSE,    // "else"
    KT_WHILE,   // "while"
    KT_NULL,    // "null"
    KT_VAR,     // "var"
    KT_RETURN,  // "return"
    KT_IFJ,     // "ifj"
    KT_IMPORT,  // "import"
    KT_STATIC,  // "static"
    KT_FOR,     // "for"
    KT_NUM,     // "num"
    KT_STRING,  // "string"
    KT_NULLTYPE,// "nulltype"
    KT_BOOL     // "bool"
} KeywordType;

typedef enum {
    OT_PLUS,                // "+"
    OT_MINUS,               // "-"
    OT_MULTIPLY,            // "*"
    OT_DIVIDE,              // "/"
    OT_ASSIGN,              // "="
    OT_EQUAL,               // "=="
    OT_NOT_EQUAL,           // "!="
    OT_LESS,                // "<"
    OT_LESS_EQUAL,          // "<="
    OT_GREATER,             // ">"
    OT_GREATER_EQUAL,       // ">="
    OT_IS,                  // "is"
} OperatorType;

typedef enum {
    ST_LPAREN,         // (
    ST_RPAREN,         // )
    ST_LBRACE,         // {
    ST_RBRACE,         // }
    ST_COMMA,          // ,
    ST_DOT,            // .
    ST_COLON,          // ":"
    ST_SEMICOLON,      // ";"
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
        bool bool_value;
    } Data;
} Token, *TokenPtr;

/* --- Function prototypes --- */

/**
 * @brief Initializes a Token with an integer literal
 */
TokenPtr token_init_int_literal(unsigned int line, double value);

/**
 * @brief Initializes a Token with a float literal
 */
TokenPtr token_init_float_literal(unsigned int line, double value);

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
 * @brief Creates a deep copy of the given Token.
 * @param token The Token to copy.
 * @return The copied token
 */
TokenPtr token_copy(TokenPtr token);

/**
 * @brief Frees any dynamic memory held by the Token (e.g., strings).
 */
void token_destroy(Token *token);

#endif //IFJ25_COMPILER_TOKEN_H