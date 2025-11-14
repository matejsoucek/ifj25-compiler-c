//
// Created by bolak on 29.10.2025.
//

#ifndef IFJ25_COMPILER_SCANNER_H
#define IFJ25_COMPILER_SCANNER_H

#include <stdio.h>
#include "types/token.h"
#include "error_codes.h"

/**
 * @brief Initializes the scanner with the given input source.
 */
int scanner_init(FILE *source);

/**
 * @brief Closes the scanner and releases resources.
 */
int scanner_close(void);

/**
 * @brief Retrieves the next token from the input source.
 */
int get_next_token(Token *token);

/**
 * @brief Sets the token with error checking.
 */
int set_token_checked(Token *token, const Token *new_token);

#endif //IFJ25_COMPILER_SCANNER_H