//
// Created by bolak on 29.10.2025.
//

#ifndef IFJ25_COMPILER_SCANNER_H
#define IFJ25_COMPILER_SCANNER_H

#include <stdio.h>
#include "types/token.h"
#include "types/list.h"

/**
 * @brief Initializes the scanner with the given input source.
 *
 * @param source Pointer to the input file to be scanned.
 * @return Returns OPERATION_OK (0) on success, or an error code such as INTERNAL_ERROR on failure.
 *         See error_codes.h for a list of possible error codes.
 */
int scanner_init(FILE *source);

/**
 * @brief Closes the scanner and releases resources.
 *
 * @return OPERATION_OK if the scanner was closed successfully.
 *         Other error codes defined in error_codes.h if an error occurred.
 */
int scanner_close(void);

/**
 * @brief Converts the entire input source into a list of tokens.
 * @return A List containing all tokens from the input source.
 */
ListPtr tokens_to_list();

/**
 * @brief Retrieves the next token from the input source.
 * @param token Pointer to a Token structure to be filled with the next token.
 * @return Error code indicating the result of the operation.
 */
int get_next_token(Token *token);

#endif //IFJ25_COMPILER_SCANNER_H