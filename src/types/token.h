//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_TOKEN_H
#define IFJ25_COMPILER_TOKEN_H

typedef enum {
    T_KEYWORD,
    T_ID,

    T_INT_LITERAL,
    T_INT_FLOAT_LITERAL,
    T_CHAR_LITERAL,
    T_STRING_LITERAL,

} TokenType;

/**
 * @struct Token
 * @brief Represents a basic data structure for handling tokens within a system.
 *
 * The Token structure is designed to encapsulate information about a single token,
 * which could be used in various contexts such as parsers, analyzers, or any token-related functionality.
 * It provides the necessary fields and methods (if needed outside this declaration)
 * to manage individual token data effectively.
 */
typedef struct Token {
    TokenType type;
    unsigned int line;

    /**
     * @union Data
     * @brief Represents a union for storing different types of token values.
     *
     * The Data union is designed to hold various types of information associated with a token.
     * It provides fields to store numeric values, string values, or identifier strings,
     * accommodating the diverse types of literals or identifiers a token might represent.
     */
    union {
        double num_value;
        char *str_value;
        char *id_value;
    } Data;
} Token;

/* --- function prototypes --- */

int token_init(Token *token);
void token_free(Token *token);

#endif //IFJ25_COMPILER_TOKEN_H