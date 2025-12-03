//
// Created by bolak on 29.10.2025.
//

#include "error_codes.h"
#include "scanner.h"
#include "types/token.h"

#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "types/list.h"

// Scanner state
static FILE *input_source = nullptr;
static unsigned int current_line = 1;
static bool first_token_processed = false;
static Token last_token = {.type = TT_EOF};

// Duplicates a string safely
static char *duplicate_string_local(const char *value) {
    if (value == NULL) return NULL;
    char *new_str = (char *) malloc(strlen(value) + 1);
    if (new_str == NULL) return NULL;
    strcpy(new_str, value);
    return new_str;
}

// Frees data associated with the last token if needed
static void free_last_token_data() {
    if (last_token.type == TT_ID || last_token.type == TT_STRING_LITERAL) {
        free(last_token.Data.str_value);
        last_token.Data.str_value = NULL;
    }
}

// Updates the last token state
static void update_last_token(const Token *new_token) {
    free_last_token_data();
    last_token.type = new_token->type;
    switch (new_token->type) {
        case TT_ID:
        case TT_STRING_LITERAL:
            last_token.Data.str_value = duplicate_string_local(new_token->Data.str_value);
            break;
        case TT_OPERATOR:
            last_token.Data.operator_type = new_token->Data.operator_type;
            break;
        case TT_SYMBOL:
            last_token.Data.symbol = new_token->Data.symbol;
            break;
        default:
            break;
    }
}

// Sets the token fields and returns appropriate status
static int set_and_return_token(Token *token, TokenType type, unsigned int line, void *data) {
    if (token->type == TT_ID || token->type == TT_STRING_LITERAL) {
        free(token->Data.str_value);
        token->Data.str_value = NULL;
    }

    token->type = type;
    token->line = line;

    switch (type) {
        case TT_INT_LITERAL:
        case TT_FLOAT_LITERAL:
            token->Data.num_value = *(double *) data;
            break;
        case TT_ID:
        case TT_STRING_LITERAL:
            token->Data.str_value = duplicate_string_local((char *) data);
            if (!token->Data.str_value) return INTERNAL_ERROR;
            break;
        case TT_KEYWORD:
            token->Data.keyword = *(KeywordType *) data;
            break;
        case TT_OPERATOR:
            token->Data.operator_type = *(OperatorType *) data;
            break;
        case TT_SYMBOL:
            token->Data.symbol = *(SymbolType *) data;
            break;
        case TT_EOL:
        case TT_EOF:
            break;
        default:
            return INTERNAL_ERROR;
    }
    update_last_token(token);
    return OPERATION_OK;
}

// --- Public API Functions ---
int scanner_init(FILE *source) {
    if (source == NULL) return INTERNAL_ERROR;
    input_source = source;
    current_line = 1;
    first_token_processed = false;
    free_last_token_data();
    last_token.type = TT_EOF;
    return OPERATION_OK;
}

// Closes the scanner and frees resources
int scanner_close(void) {
    input_source = NULL;
    free_last_token_data();
    last_token.type = TT_EOF;
    first_token_processed = false;
    return OPERATION_OK;
}

// Retrieves the next token from the input source
int get_next_token(Token *token) {
    if (!token || !input_source) return INTERNAL_ERROR;

    int c;
    while (1) {
        // Main loop to skip whitespace, comments, and handle EOLs
        c = fgetc(input_source);

        if (c == EOF) {
            return set_and_return_token(token, TT_EOF, current_line, NULL);
        }

        // 1. Skip spaces and tabs
        if (c == ' ' || c == '\t' || c == '\r') {
            continue;
        }

        // 2. Skip comments
        if (c == '/') {
            int next_c = fgetc(input_source);
            if (next_c == '/') {
                // Single-line comment
                while ((c = fgetc(input_source)) != EOF && c != '\n');
                if (c == '\n') ungetc(c, input_source);
                continue;
            }
            if (next_c == '*') {
                // Multi-line comment
                int nesting_level = 1; // start with one level of nesting because we found /*
                int prev_c = 0;

                while (nesting_level > 0 && (c = fgetc(input_source)) != EOF) {
                    if (c == '\n') current_line++;

                    if (prev_c == '/' && c == '*') {
                        nesting_level++; // Found nested /*
                    } else if (prev_c == '*' && c == '/') {
                        nesting_level--; // Found */
                    }
                    prev_c = c;
                }
                if (nesting_level > 0) return LEXICAL_ERROR; // Unclosed comment
                continue;
            }
            ungetc(next_c, input_source);
            // It's a division operator, fall through to process it
            c = '/';
        }

        // 3. Handle EOL
        if (c == '\n') {
            current_line++;
            if (!first_token_processed) continue; // Ignore EOLs at the start

            bool ignore_eol = false;
            if (last_token.type == TT_OPERATOR && last_token.Data.operator_type != OT_ASSIGN) {
                ignore_eol = true;
            } else if (last_token.type == TT_SYMBOL && (
                           last_token.Data.symbol == ST_DOT || last_token.Data.symbol == ST_COMMA)) {
                ignore_eol = true;
            }

            if (ignore_eol) {
                continue;
            }

            if (last_token.type != TT_EOL) {
                return set_and_return_token(token, TT_EOL, current_line - 1, NULL);
            }
            // If last token was EOL, just continue to merge them
            continue;
        }

        // 4. If it's none of the above, it's a real token. Break the loop.
        break;
    }

    first_token_processed = true;

    // identifiers and keywords
    if (isalpha(c) || c == '_') {
        char buffer[128] = {0};
        size_t len = 0;
        buffer[len++] = (char) c;

        while ((c = fgetc(input_source)) != EOF && (isalnum(c) || c == '_')) {
            if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
            buffer[len++] = (char) c;
        }
        if (c != EOF) ungetc(c, input_source);

        if (strcmp(buffer, "if") == 0) {
            KeywordType kw = KT_IF;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "else") == 0) {
            KeywordType kw = KT_ELSE;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "while") == 0) {
            KeywordType kw = KT_WHILE;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "return") == 0) {
            KeywordType kw = KT_RETURN;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "for") == 0) {
            KeywordType kw = KT_FOR;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "class") == 0) {
            KeywordType kw = KT_CLASS;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "is") == 0) {
            OperatorType op = OT_IS;
            return set_and_return_token(token, TT_OPERATOR, current_line, &op);
        }
        if (strcmp(buffer, "null") == 0) {
            KeywordType kw = KT_NULL;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "var") == 0) {
            KeywordType kw = KT_VAR;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "Ifj") == 0) {
            KeywordType kw = KT_IFJ;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "import") == 0) {
            KeywordType kw = KT_IMPORT;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "static") == 0) {
            KeywordType kw = KT_STATIC;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "Num") == 0) {
            KeywordType kw = KT_NUM;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "String") == 0) {
            KeywordType kw = KT_STRING;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }
        if (strcmp(buffer, "Null") == 0) {
            KeywordType kw = KT_NULLTYPE;
            return set_and_return_token(token, TT_KEYWORD, current_line, &kw);
        }

        return set_and_return_token(token, TT_ID, current_line, buffer);
    }

    // numbers
    if (isdigit(c)) {
        char buffer[128] = {0};
        size_t len = 0;
        buffer[len++] = (char) c;

        // Check hex prefix
        if (c == '0') {
            int next_c = fgetc(input_source);
            if (next_c == 'x' || next_c == 'X') {
                buffer[len++] = (char) next_c; // 'x'

                size_t hex_start_len = len; // Mark position after "0x"
                while ((c = fgetc(input_source)) != EOF && isxdigit(c)) {
                    if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
                    buffer[len++] = (char) c;
                }
                if (c != EOF) ungetc(c, input_source);

                // Check if at least one digit followed "0x"
                if (len == hex_start_len) return LEXICAL_ERROR;

                // Convert the hex string
                char *endptr;
                long long int_val = strtoll(buffer, &endptr, 0); // Base 0 auto-detects "0x"
                if (*endptr != '\0') return LEXICAL_ERROR;

                // Convert hex string to integer
                double val = (double) int_val;
                return set_and_return_token(token, TT_INT_LITERAL, current_line, &val);
            }

            // If after first 0 we have a digit, it's an error (leading zeros not allowed)
            if (next_c != EOF && isdigit(next_c)) {
                return LEXICAL_ERROR;
            }
            if (next_c != EOF) ungetc(next_c, input_source);
        }

        // Decimal and floating-point number processing
        bool is_float = false;
        while ((c = fgetc(input_source)) != EOF) {
            if (isdigit(c)) {
                // continue
            } else if (c == '.' && !is_float) {
                // Character is a dot, and it's the first one
                int next_c = fgetc(input_source);
                if (isdigit(next_c)) {
                    ungetc(next_c, input_source);
                    is_float = true;
                } else {
                    ungetc(next_c, input_source);
                    break;
                }
            } else if ((c == 'e' || c == 'E') && strchr(buffer, 'e') == NULL && strchr(buffer, 'E') == NULL) {
                // Character is the exponent 'e' or 'E'
                is_float = true;
                if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
                buffer[len++] = (char) c;

                // Check for an optional sign (+/-) after the exponent
                int sign = fgetc(input_source);
                if (sign == '+' || sign == '-') {
                    if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
                    buffer[len++] = (char) sign;
                } else {
                    ungetc(sign, input_source);
                }

                // An exponent must be followed by at least one digit
                int exp_digit = fgetc(input_source);
                if (!isdigit(exp_digit)) {
                    if (exp_digit != EOF) ungetc(exp_digit, input_source);
                    return LEXICAL_ERROR;
                }
                // Put the valid digit back and let the main loop handle it
                ungetc(exp_digit, input_source);
                continue;
            } else {
                // Any other character signifies the end of the number
                break;
            }

            // Add the valid character to the buffer
            if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
            buffer[len++] = (char) c;
        }
        if (c != EOF) ungetc(c, input_source);

        // kontrol what we have after the digit
        int next_char_after_number = fgetc(input_source);

        if (next_char_after_number != EOF) {
            if (isalpha(next_char_after_number)) {
                ungetc(next_char_after_number, input_source);
                return LEXICAL_ERROR;
            }
            ungetc(next_char_after_number, input_source);
        }

        ungetc(next_char_after_number, input_source);

        // Conversion
        char *endptr;
        double val = strtod(buffer, &endptr);
        if (*endptr != '\0') return LEXICAL_ERROR;

        return set_and_return_token(token, is_float ? TT_FLOAT_LITERAL : TT_INT_LITERAL, current_line, &val);
    }

    // string literals
    if (c == '"') {
        unsigned int start_line = current_line;

        // check for a multi-line string
        int next_c1 = fgetc(input_source);
        int next_c2 = fgetc(input_source);

        if (next_c1 == '"' && next_c2 == '"') {
            // Multi-line string
            char buffer[1024] = {0};
            size_t len = 0;
            int prev_c1 = 0;
            int prev_c2 = 0;

            while ((c = fgetc(input_source)) != EOF) {
                // Check for the closing triple quotes
                if (prev_c1 == '"' && prev_c2 == '"' && c == '"') {
                    len -= 2; // Remove the last two quotes from the buffer
                    buffer[len] = '\0';
                    break;
                }
                if (c == '\n') current_line++;
                if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;
                buffer[len++] = (char) c;
                prev_c1 = prev_c2;
                prev_c2 = c;
            }
            if (c == EOF) return LEXICAL_ERROR;

            return set_and_return_token(token, TT_STRING_LITERAL, start_line, buffer);
        }
        // single-line string
        if (next_c2 != EOF) ungetc(next_c2, input_source);
        if (next_c1 != EOF) ungetc(next_c1, input_source);

        char buffer[256] = {0};
        size_t len = 0;
        bool escape = false;

        while (1) {
            c = fgetc(input_source);
            if (c == EOF || (c == '\n' && !escape)) return LEXICAL_ERROR;
            if (len >= sizeof(buffer) - 1) return LEXICAL_ERROR;

            if (escape) {
                switch (c) {
                    case 'n':
                        buffer[len++] = '\n';
                        break;
                    case 't':
                        buffer[len++] = '\t';
                        break;
                    case 'r':
                        buffer[len++] = '\r';
                        break;
                    case '\\':
                        buffer[len++] = '\\';
                        break;
                    case '"':
                        buffer[len++] = '"';
                        break;
                    case 'x': {
                        int hex1 = fgetc(input_source);
                        int hex2 = fgetc(input_source);

                        if (hex1 == EOF || hex2 == EOF) {
                            return LEXICAL_ERROR;
                        }

                        if (isxdigit(hex1) && isxdigit(hex2)) {
                            char hex_str[3] = {(char) hex1, (char) hex2, '\0'};
                            long value = strtol(hex_str, nullptr, 16);

                            buffer[len++] = (char) value;
                        } else {
                            return LEXICAL_ERROR;
                        }
                        break;
                    }
                    default:
                        return LEXICAL_ERROR;
                }
                escape = false;
            } else if (c == '\\') {
                escape = true;
            } else if (c == '"') {
                break;
            } else {
                buffer[len++] = (char) c;
            }
        }
        return set_and_return_token(token, TT_STRING_LITERAL, start_line, buffer);
    }

    // operators
    if (c == '+') {
        OperatorType op = OT_PLUS;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '-') {
        OperatorType op = OT_MINUS;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '*') {
        OperatorType op = OT_MULTIPLY;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '/') {
        OperatorType op = OT_DIVIDE;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '=') {
        int n = fgetc(input_source);
        if (n == '=') {
            OperatorType op = OT_EQUAL;
            return set_and_return_token(token, TT_OPERATOR, current_line, &op);
        }
        ungetc(n, input_source);
        OperatorType op = OT_ASSIGN;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '!') {
        int n = fgetc(input_source);
        if (n == '=') {
            OperatorType op = OT_NOT_EQUAL;
            return set_and_return_token(token, TT_OPERATOR, current_line, &op);
        }
        ungetc(n, input_source);
        return LEXICAL_ERROR;
    }
    if (c == '<') {
        int n = fgetc(input_source);
        if (n == '=') {
            OperatorType op = OT_LESS_EQUAL;
            return set_and_return_token(token, TT_OPERATOR, current_line, &op);
        }
        ungetc(n, input_source);
        OperatorType op = OT_LESS;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }
    if (c == '>') {
        int n = fgetc(input_source);
        if (n == '=') {
            OperatorType op = OT_GREATER_EQUAL;
            return set_and_return_token(token, TT_OPERATOR, current_line, &op);
        }
        ungetc(n, input_source);
        OperatorType op = OT_GREATER;
        return set_and_return_token(token, TT_OPERATOR, current_line, &op);
    }

    // symbols
    if (c == '(') {
        SymbolType s = ST_LPAREN;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == ')') {
        SymbolType s = ST_RPAREN;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == '{') {
        SymbolType s = ST_LBRACE;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == '}') {
        SymbolType s = ST_RBRACE;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == ',') {
        SymbolType s = ST_COMMA;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == '.') {
        SymbolType s = ST_DOT;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == ':') {
        SymbolType s = ST_COLON;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }
    if (c == ';') {
        SymbolType s = ST_SEMICOLON;
        return set_and_return_token(token, TT_SYMBOL, current_line, &s);
    }

    return LEXICAL_ERROR;
}

// Converts all tokens from the input source into a list
ListPtr tokens_to_list() {
    List *list = NULL;
    list_init(&list, DLL_TYPE_TOKEN);
    if (list == NULL) exit(INTERNAL_ERROR);

    Token token = {0};
    while (1) {
        if (get_next_token(&token) != OPERATION_OK) {
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) free(token.Data.str_value);
            list_free(list);
            exit(LEXICAL_ERROR);
        }

        if (token.type == TT_EOF) {
            TokenPtr eof_copy = token_copy(&token);
            list_append(list, eof_copy);
            break;
        }

        TokenPtr copy = token_copy(&token);
        if (!copy) {
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) free(token.Data.str_value);
            list_free(list);
            exit(INTERNAL_ERROR);
        }

        if (list_append(list, copy) != OPERATION_OK) {
            token_destroy(copy);
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) free(token.Data.str_value);
            list_free(list);
            exit(INTERNAL_ERROR);
        }
    }

    if (token.type == TT_ID || token.type == TT_STRING_LITERAL) {
        free(token.Data.str_value);
    }

    return list;
}
