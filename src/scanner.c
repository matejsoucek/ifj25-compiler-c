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
        return INTERNAL_ERROR;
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
    if (token == NULL) {
        return INTERNAL_ERROR;
    }
    if (input_source == NULL) {
        return INTERNAL_ERROR;
    }
    int c;
    while ((c = fgetc(input_source)) != EOF) {

        // skip white characters
        if (isspace(c)) {
            if (c == '\n') current_line++;
            continue;
        }

        // skip comments
        if (c == '/') {
            int next_c = fgetc(input_source);
            if (next_c == '/') {
                // single-line comment
                while ((c = fgetc(input_source)) != EOF && c != '\n');
                if (c == '\n') current_line++;
                continue;
            }
            else if (next_c == '*') {
                // multi-line comment
                int prev_c = 0;
                while ((c = fgetc(input_source)) != EOF) {
                    if (c == '\n') current_line++;
                    if (prev_c == '*' && c == '/') {
                        break;
                    }
                    prev_c = c;
                }
                if (c == EOF) {
                    return LEXICAL_ERROR; // unclosed comment
                }
                continue;
            }
            else {
                ungetc(next_c, input_source);
                *token = *token_init_operator(current_line, OT_DIVIDE);
                return OPERATION_OK;
            }
        }

        // identifiers and keywords
        if (isalpha(c) || c == '_') {
            char buffer[128];
            size_t len = 0;

            buffer[len++] = c;
            while ((c = fgetc(input_source)), isalnum(c) || c == '_') {
                if (len >= sizeof(buffer) - 1) {
                    return LEXICAL_ERROR;
                }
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
            else if (strcmp(buffer, "while") == 0) {
                *token = *token_init_keyword(current_line, KT_WHILE);
            }
            else if (strcmp(buffer, "return") == 0) {
                *token = *token_init_keyword(current_line, KT_RETURN);
            }
            else if (strcmp(buffer, "for") == 0) {
                *token = *token_init_keyword(current_line, KT_FOR);
            }
            else if (strcmp(buffer, "class") == 0) {
                *token = *token_init_keyword(current_line, KT_CLASS);
            }
            else if (strcmp(buffer, "is") == 0) {
                *token = *token_init_keyword(current_line, KT_IS);
            }
            else if (strcmp(buffer, "null") == 0) {
                *token = *token_init_keyword(current_line, KT_NULL);
            }
            else if (strcmp(buffer, "var") == 0) {
                *token = *token_init_keyword(current_line, KT_VAR);
            }
            else if (strcmp(buffer, "ifj") == 0) {
                *token = *token_init_keyword(current_line, KT_IFJ);
            }
            else if (strcmp(buffer, "import") == 0) {
                *token = *token_init_keyword(current_line, KT_IMPORT);
            }
            else if (strcmp(buffer, "static") == 0) {
                *token = *token_init_keyword(current_line, KT_STATIC);
            }
            else if (strcmp(buffer, "num") == 0) {
                *token = *token_init_keyword(current_line, KT_NUM);
            }
            else if (strcmp(buffer, "string") == 0) {
                *token = *token_init_keyword(current_line, KT_STRING);
            }
            else if (strcmp(buffer, "nulltype") == 0) {
                *token = *token_init_keyword(current_line, KT_NULLTYPE);
            }
            else {
                *token = *token_init_id(current_line, buffer);
            }
            return OPERATION_OK;
        }

        // numbers
        if (isdigit(c)) {
            char buffer[128];
            size_t len = 0;
            int decimal_point_seen = 0;
            buffer[len++] = c;
            while ((c = fgetc(input_source)), isdigit(c) || c == '.') {
                if (len >= sizeof(buffer) - 1) {
                    return LEXICAL_ERROR;
                }
                if (c == '.') {
                    if (decimal_point_seen) {
                        return LEXICAL_ERROR;
                    }
                    decimal_point_seen = 1;
                    // Look ahead: next character must be a digit
                    int next_c = fgetc(input_source);
                    if (!isdigit(next_c)) {
                        if (next_c != EOF) ungetc(next_c, input_source);
                        return LEXICAL_ERROR;
                    }
                    if (len >= sizeof(buffer) - 1) {
                        return LEXICAL_ERROR;
                    }
                    buffer[len++] = (unsigned char)c; // add '.'
                    c = next_c; // process the digit after '.'
                }
                buffer[len++] = (unsigned char)c;
            }
            buffer[len] = '\0';
            ungetc(c, input_source);

            char *endptr;
            double val = strtod(buffer, &endptr);
            if (*endptr != '\0') {
                return LEXICAL_ERROR;
            }
            *token = *token_init_number(current_line, val);
            return OPERATION_OK;
        }

        // strings
        if (c == '"') {
            char buffer[256];
            unsigned long len = 0;
            int escape = 0;
            while (1) {
                c = fgetc(input_source);
                if (c == EOF) {
                    return LEXICAL_ERROR;
                }
                if (escape) {
                    switch (c) {
                        case 'n': buffer[len++] = '\n'; break;
                        case 't': buffer[len++] = '\t'; break;
                        case 'r': buffer[len++] = '\r'; break;
                        case '\\': buffer[len++] = '\\'; break;
                        case '"': buffer[len++] = '"'; break;
                        case '\'': buffer[len++] = '\''; break;
                        case '0': buffer[len++] = '\0'; break;
                        default:
                            buffer[len++] = c; // Unknown escape, treat as literal
                            break;
                    }
                    escape = 0;
                } else if (c == '\\') {
                    escape = 1;
                } else if (c == '"') {
                    break;
                } else {
                    if (len >= sizeof(buffer) - 1) {
                        return LEXICAL_ERROR;
                    }
                    buffer[len++] = c;
                }
                if (len >= sizeof(buffer) - 1) {
                    return LEXICAL_ERROR;
                }
            }
            if (c == '\n') {
                return LEXICAL_ERROR;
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
        if (c == '*') {
            *token = *token_init_operator(current_line, OT_MULTIPLY);
            return OPERATION_OK;
        }
        /*
         * Check it in comments block
         *
        if (c == '/') {
            *token = *token_init_operator(current_line, OT_DIVIDE);
            return OPERATION_OK;
        }
        */
        if (c == '=') {
            int next = fgetc(input_source);
            if (next == '=') {
                *token = *token_init_operator(current_line, OT_EQUAL);
            }
            else {
                ungetc(next, input_source);
                *token = *token_init_operator(current_line, OT_ASSIGN);
            }
            return OPERATION_OK;
        }
        if (c == '!') {
            int next = fgetc(input_source);
            if (next == '=') {
                *token = *token_init_operator(current_line, OT_NOT_EQUAL);
                return OPERATION_OK;
            }
            else {
                return LEXICAL_ERROR;
            }
        }
        if (c == '<') {
            int next = fgetc(input_source);
            if (next == '=') {
                *token = *token_init_operator(current_line, OT_LESS_EQUAL);
            }
            else {
                ungetc(next, input_source);
                *token = *token_init_operator(current_line, OT_LESS);
            }
            return OPERATION_OK;
        }
        if (c == '>') {
            int next = fgetc(input_source);
            if (next == '=') {
                *token = *token_init_operator(current_line, OT_GREATER_EQUAL);
            }
            else {
                ungetc(next, input_source);
                *token = *token_init_operator(current_line, OT_GREATER);
            }
            return OPERATION_OK;
        }

        // symbols
        if (c == '(') {
            *token = *token_init_symbol(current_line, ST_LPAREN);
            return OPERATION_OK;
        }
        if (c == ')') {
            *token = *token_init_symbol(current_line, ST_RPAREN);
            return OPERATION_OK;
        }
        if (c == '{') {
            *token = *token_init_symbol(current_line, ST_LBRACE);
            return OPERATION_OK;
        }
        if (c == '}') {
            *token = *token_init_symbol(current_line, ST_RBRACE);
            return OPERATION_OK;
        }
        if (c == ',') {
            *token = *token_init_symbol(current_line, ST_COMMA);
            return OPERATION_OK;
        }
        if (c == '.') {
            *token = *token_init_symbol(current_line, ST_DOT);
            return OPERATION_OK;
        }
        if (c == ':') {
            *token = *token_init_symbol(current_line, ST_COLON);
            return OPERATION_OK;
        }
        if (c == ';') {
            *token = *token_init_symbol(current_line, ST_SEMICOLON);
            return OPERATION_OK;
        }
        fprintf(stderr, "Lexical error: unrecognized character '%c' (ASCII %d) at line %u\n", c, c, current_line);
        return LEXICAL_ERROR;
    }
    token->type = TT_EOF;
    token->line = current_line;
    return OPERATION_OK;
}

