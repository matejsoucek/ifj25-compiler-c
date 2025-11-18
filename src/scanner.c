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

int scanner_init(FILE *source) {
    if (source == nullptr) {
        return INTERNAL_ERROR;
    }
    input_source = source;
    current_line = 1;   // resets current_line to 1 for each new input source
    return OPERATION_OK;
}

int scanner_close(void) {
    input_source = nullptr;
    return OPERATION_OK;
}

int set_token_checked(Token *token, const Token *new_token) {
    if (!token || !new_token) {
        return INTERNAL_ERROR;
    }

    if (token->type == TT_ID || token->type == TT_STRING_LITERAL) {
        free(token->Data.str_value);
        token->Data.str_value = nullptr;
    }

    token->type = new_token->type;
    token->line = new_token->line;

    switch (new_token->type) {
        case TT_INT_LITERAL:
        case TT_FLOAT_LITERAL:
            token->Data.num_value = new_token->Data.num_value;
            break;

        case TT_OPERATOR:
            token->Data.operator_type = new_token->Data.operator_type;
            break;

        case TT_SYMBOL:
            token->Data.symbol = new_token->Data.symbol;
            break;

        case TT_KEYWORD:
            token->Data.keyword = new_token->Data.keyword;
            break;

        case TT_ID:
        case TT_STRING_LITERAL:
            token->Data.str_value = strdup(new_token->Data.str_value);
            if (!token->Data.str_value) {
                return INTERNAL_ERROR;
            }
            break;

        default:
            break;
    }

    return OPERATION_OK;
}

static int set_keyword_token(Token *token, const KeywordType kt, const unsigned int line) {
    Token *tmp_token = token_init_keyword(line, kt);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_operator_token(Token *token, const OperatorType ot, const unsigned int line) {
    Token *tmp_token = token_init_operator(line, ot);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_symbol_token(Token *token, const SymbolType st, const unsigned int line) {
    Token *tmp_token = token_init_symbol(line, st);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_int_literal_token(Token *token, const double value, const unsigned int line) {
    Token *tmp_token = token_init_int_literal(line, value);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_float_literal_token(Token *token, const double value, const unsigned int line) {
    Token *tmp_token = token_init_float_literal(line, value);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_id_token(Token *token, const char *id_str, const unsigned int line) {
    Token *tmp_token = token_init_id(line, id_str);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_string_token(Token *token, const char *str, const unsigned int line) {
    Token *tmp_token = token_init_string(line, str);
    if (!tmp_token) return INTERNAL_ERROR;
    const int result = set_token_checked(token, tmp_token);
    token_destroy(tmp_token);
    return result;
}

static int set_eol_token(Token *token, const unsigned int line) {
    token->type = TT_EOL;
    token->line = line;
    return OPERATION_OK;
}

int get_next_token(Token *token) {
    if (token == nullptr) {
        return INTERNAL_ERROR;
    }
    if (input_source == nullptr) {
        return INTERNAL_ERROR;
    }
    int c;
    while ((c = fgetc(input_source)) != EOF) {

        // whitespace except newline
        if (c == ' ' || c == '\t' || c == '\r') {
            continue;
        }

        // newline, token EOL (merge multiple)
        if (c == '\n') {
            current_line++;
            // skip more newlines
            int next;
            while ((next = fgetc(input_source)) == '\n') {
                current_line++;
            }
            if (next != EOF) ungetc(next, input_source);
            return set_eol_token(token, current_line - 1);
        }

        // skip comments
        if (c == '/') {
            const int next_c = fgetc(input_source);
            if (next_c == '/') {
                // single-line comment, spotřebuj vše až do '\n' nebo EOF
                while ((c = fgetc(input_source)) != EOF && c != '\n') {
                    // jen čti
                }
                // Pokud jsme skončili na '\n', vrátíme EOL
                if (c == '\n') {
                    // \n jsme už spotřebovali, takže ho nemusíme vracet (ungetc)
                    // a rovnou zpracujeme jako EOL
                    current_line++;
                    // sloučení více EOL do jednoho (stejná logika jako v původním EOL bloku)
                    int next;
                    while ((next = fgetc(input_source)) == '\n') {
                        current_line++;
                    }
                    if (next != EOF) ungetc(next, input_source);
                    return set_eol_token(token, current_line - 1);
                }
                // Pokud jsme na EOF, smyčka se v další iteraci ukončí
                continue;
            }
            if (next_c == '*') {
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
            // Pokud to nebyl komentář, vrať znak a zpracuj jako operátor dělení
            ungetc(next_c, input_source);
            return set_operator_token(token, OT_DIVIDE, current_line);
        }

        // identifiers and keywords
        if (isalpha(c) || c == '_') {
            char buffer[128];
            size_t len = 0;

            buffer[len++] = (char)c;
            while ((c = fgetc(input_source)) != EOF && (isalnum(c) || c == '_')) {
                if (len >= sizeof(buffer) - 1) {
                    return LEXICAL_ERROR;
                }
                buffer[len++] = (char)c;
            }
            buffer[len] = '\0';
            ungetc(c, input_source);

            if (strcmp(buffer, "if") == 0) {
                return set_keyword_token(token, KT_IF, current_line);
            }
            if (strcmp(buffer, "else") == 0) {
                return set_keyword_token(token, KT_ELSE, current_line);
            }
            if (strcmp(buffer, "while") == 0) {
                return set_keyword_token(token, KT_WHILE, current_line);
            }
            if (strcmp(buffer, "return") == 0) {
                return set_keyword_token(token, KT_RETURN, current_line);
            }
            if (strcmp(buffer, "for") == 0) {
                return set_keyword_token(token, KT_FOR, current_line);
            }
            if (strcmp(buffer, "class") == 0) {
                return set_keyword_token(token, KT_CLASS, current_line);
            }
            if (strcmp(buffer, "is") == 0) {
                return set_operator_token(token, OT_IS, current_line);
            }
            if (strcmp(buffer, "null") == 0) {
                return set_keyword_token(token, KT_NULL, current_line);
            }
            if (strcmp(buffer, "var") == 0) {
                return set_keyword_token(token, KT_VAR, current_line);
            }
            if (strcmp(buffer, "ifj") == 0) {
                return set_keyword_token(token, KT_IFJ, current_line);
            }
            if (strcmp(buffer, "import") == 0) {
                return set_keyword_token(token, KT_IMPORT, current_line);
            }
            if (strcmp(buffer, "static") == 0) {
                return set_keyword_token(token, KT_STATIC, current_line);
            }
            if (strcmp(buffer, "num") == 0) {
                return set_keyword_token(token, KT_NUM, current_line);
            }
            if (strcmp(buffer, "string") == 0) {
                return set_keyword_token(token, KT_STRING, current_line);
            }
            if (strcmp(buffer, "nulltype") == 0) {
                return set_keyword_token(token, KT_NULLTYPE, current_line);
            }
            return set_id_token(token, buffer, current_line);
        }

        // numbers
        if (isdigit(c)) {
            char buffer[128];
            size_t len = 0;
            int decimal_point_seen = 0;

            buffer[len++] = (char)c;
            while ((c = fgetc(input_source)) != EOF && (isdigit(c) || c == '.')) {
                if (len >= sizeof(buffer) - 1) {
                    return LEXICAL_ERROR;
                }
                if (c == '.') {
                    if (decimal_point_seen) {
                        return LEXICAL_ERROR;
                    }
                    decimal_point_seen = 1;

                    const int next_c = fgetc(input_source);
                    if (!isdigit(next_c)) {
                        if (next_c != EOF) ungetc(next_c, input_source);
                        ungetc('.', input_source); // Unget the decimal point
                        return LEXICAL_ERROR;
                    }

                    buffer[len++] = '.';
                    c = next_c;          // process the digit after dot
                }

                buffer[len++] = (char)c;
            }
            buffer[len] = '\0';
            ungetc(c, input_source);

            if (decimal_point_seen) {
                // FLOAT literal
                char *endptr;
                const double val = strtod(buffer, &endptr);
                if (*endptr != '\0') return LEXICAL_ERROR;

                return set_float_literal_token(token, val, current_line);
            }

            // INT literal
            char *endptr;
            const double val = strtod(buffer, &endptr);
            if (*endptr != '\0') return LEXICAL_ERROR;

            return set_int_literal_token(token, val, current_line);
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
                    if (len >= sizeof(buffer) - 1) {
                        return LEXICAL_ERROR;
                    }
                    switch (c) {
                        case 'n': buffer[len++] = '\n'; break;
                        case 't': buffer[len++] = '\t'; break;
                        case 'r': buffer[len++] = '\r'; break;
                        case '\\': buffer[len++] = '\\'; break;
                        case '"': buffer[len++] = '"'; break;
                        case '\'': buffer[len++] = '\''; break;
                        default:
                            return LEXICAL_ERROR; // Unknown escape sequence
                    }
                    escape = 0;
                } else if (c == '\\') {
                    escape = 1;
                } else if (c == '"') {
                    break;
                } else {
                    if (c == '\n') {
                        current_line++;
                        return LEXICAL_ERROR;
                    }
                    if (len >= sizeof(buffer) - 1) {
                        return LEXICAL_ERROR;
                    }
                    buffer[len++] = (char)c;
                }

            }
            buffer[len] = '\0';
            return set_string_token(token, buffer, current_line);
        }

        // operators
        if (c == '+') {
            return set_operator_token(token, OT_PLUS, current_line);
        }
        if (c == '-') {
            return set_operator_token(token, OT_MINUS, current_line);
        }
        if (c == '*') {
            return set_operator_token(token, OT_MULTIPLY, current_line);
        }
        if (c == '=') {
            const int next = fgetc(input_source);
            if (next == '=') {
                return set_operator_token(token, OT_EQUAL, current_line);
            }
            ungetc(next, input_source);
            return set_operator_token(token, OT_ASSIGN, current_line);
        }
        if (c == '!') {
            const int next = fgetc(input_source);
            if (next == '=') {
                return set_operator_token(token, OT_NOT_EQUAL, current_line);
            }
            ungetc(next, input_source);
            return LEXICAL_ERROR;
        }
        if (c == '<') {
            const int next = fgetc(input_source);
            if (next == '=') {
                return set_operator_token(token, OT_LESS_EQUAL, current_line);
            }
            ungetc(next, input_source);
            return set_operator_token(token, OT_LESS, current_line);
        }
        if (c == '>') {
            const int next = fgetc(input_source);
            if (next == '=') {
                return set_operator_token(token, OT_GREATER_EQUAL, current_line);
            }
            ungetc(next, input_source);
            return set_operator_token(token, OT_GREATER, current_line);
        }

        // symbols
        if (c == '(') {
            return set_symbol_token(token, ST_LPAREN, current_line);
        }
        if (c == ')') {
            return set_symbol_token(token, ST_RPAREN, current_line);
        }
        if (c == '{') {
            return set_symbol_token(token, ST_LBRACE, current_line);
        }
        if (c == '}') {
            return set_symbol_token(token, ST_RBRACE, current_line);
        }
        if (c == ',') {
            return set_symbol_token(token, ST_COMMA, current_line);
        }
        if (c == '.') {
            return set_symbol_token(token, ST_DOT, current_line);
        }
        if (c == ':') {
            return set_symbol_token(token, ST_COLON, current_line);
        }
        if (c == ';') {
            return set_symbol_token(token, ST_SEMICOLON, current_line);
        }
        fprintf(stderr, "Lexical error: unrecognized character '%c' (ASCII %d) at line %u\n", c, c, current_line);
        return LEXICAL_ERROR;
    }

    if (token->type == TT_ID || token->type == TT_STRING_LITERAL) {
        if (token->Data.str_value != nullptr) {
            free(token->Data.str_value);
            token->Data.str_value = nullptr;
        }
    }

    token->type = TT_EOF;
    token->line = current_line;
    return OPERATION_OK;
}

ListPtr tokens_to_list() {
    List *list = nullptr;
    list_init(&list, DLL_TYPE_TOKEN);

    if (list == nullptr) exit(INTERNAL_ERROR);

    int status = OPERATION_OK;
    Token token = {0}; // Local token on the stack

    while (1) {
        // Get next token
        status = get_next_token(&token);
        if (status != OPERATION_OK) {
            // If an error occurred, we must free the string's memory, if any.
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) {
                free(token.Data.str_value);
            }
            list_free(list);
            exit(status);
        }

        // Create a deep copy of the token to store in the list
        TokenPtr copy = token_copy(&token);

        if (!copy) {
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) {
                free(token.Data.str_value);
            }
            list_free(list);
            exit(INTERNAL_ERROR);
        }

        // Insert the copy into the list
        if (list_append(list, copy) != OPERATION_OK) {
            token_destroy(copy); // Failed to insert the copy, we must free it
            if (token.type == TT_ID || token.type == TT_STRING_LITERAL) {
                free(token.Data.str_value);
            }
            list_free(list);
            exit(INTERNAL_ERROR);
        }

        // Stop after EOF
        if (copy->type == TT_EOF) {
            break;
        }
    }

    // Free the memory of the last string in the local token (best practice)
    if (token.type == TT_ID || token.type == TT_STRING_LITERAL) {
        free(token.Data.str_value);
        token.Data.str_value = nullptr;
    }

    return list;
}

