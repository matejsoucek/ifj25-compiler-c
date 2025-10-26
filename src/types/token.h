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
 */
typedef struct Token {
    TokenType type;
    unsigned int line;

    /**
     * @union Data
     * @brief Represents a union for storing different types of token values.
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