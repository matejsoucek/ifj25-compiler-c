//
// Created by bolak on 29.10.2025.
//

#include "error_codes.h"
#include "scanner.h"
#include "types/token.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>

// Scanner state
static FILE *input_source = NULL;
static unsigned int current_line = 1;

int scanner_init(FILE *source) {
    if (source == NULL) {
        return SEMANTIC_PARAM_ERROR;
    }
    input_source = source;
    current_line = 1;
    return OPERATION_OK;
}

int scanner_close(void) {
    input_source = NULL;
    return OPERATION_OK;
}

int get_next_token(Token *token) {
    int c;
    while ((c = fgetc(input_source)) != EOF) {

        // skip white characters
        if (isspace(c)) {
            if (c == '\n') current_line++;
            continue;
        }

        // identifiers and keywords
        if (isalpha(c) || c == '_') {
            char buffer[128];
            int len = 0;
            buffer[len++] = c;

            while ((c = fgetc(input_source)), isalnum(c) || c == '_') {
                buffer[len++] = c;
            }
            buffer[len] = '\0';
            ungetc(c, input_source);

            if (strcmp(buffer, "if") == 0) {
                *token = *token_init_keyword(current_line, KT_IF);
            }
            else if (strcmp(buffer, "else") == 0) {
                *token = *token_init_keyword(current_line, KT_ELSE);
            }
            else {
                *token = *token_init_id(current_line, buffer);
            }
            return OPERATION_OK;
        }

        // numbers
        if (isdigit(c)) {
            char buffer[128];
            int len = 0;
            buffer[len++] = c;
            while ((c = fgetc(input_source)), isdigit(c) || c == '.') {
                buffer[len++] = c;
            }
            buffer[len] = '\0';
            ungetc(c, input_source);

            double val = atof(buffer);
            *token = *token_init_number(current_line, val);
            return OPERATION_OK;
        }

        // strings
        if (c == '"') {
            char buffer[256];
            int len = 0;
            while ((c = fgetc(input_source)) != '"' && c != EOF) {
                buffer[len++] = c;
            }
            buffer[len] = '\0';
            *token = *token_init_string(current_line, buffer);
            return OPERATION_OK;
        }

        // operators
        if (c == '+') {
            *token = *token_init_operator(current_line, OT_PLUS);
            return OPERATION_OK;
        }
        if (c == '-') {
            *token = *token_init_operator(current_line, OT_MINUS);
            return OPERATION_OK;
        }
        if (c == '=') {
            *token = *token_init_operator(current_line, OT_ASSIGN);
            return OPERATION_OK;
        }


    }

    return EOF;
}


