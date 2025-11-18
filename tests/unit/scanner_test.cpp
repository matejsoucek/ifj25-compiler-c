//
// Created by bolak on 18.11.2025.
//

#include <gtest/gtest.h>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <iomanip>

extern "C" {
#include "scanner.h"
#include "types/token.h"
#include "error_codes.h"
}

// ANSI escape codes
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define BLUE    "\033[34m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

// Helper: create a FILE* from string
FILE* fmemopen_wrapper(const char* str) {
    return fmemopen((void*)str, strlen(str), "r");
}

// Helper: map TokenType to string
const char* token_type_to_string(TokenType type) {
    switch(type) {
        case TT_INT_LITERAL: return "INT_LITERAL";
        case TT_FLOAT_LITERAL: return "FLOAT_LITERAL";
        case TT_STRING_LITERAL: return "STRING_LITERAL";
        case TT_ID: return "ID";
        case TT_KEYWORD: return "KEYWORD";
        case TT_OPERATOR: return "OPERATOR";
        case TT_SYMBOL: return "SYMBOL";
        case TT_EOL: return "EOL";
        case TT_EOF: return "EOF";
        case TT_BOOLEAN: return "BOOLEAN";
        default: return "UNKNOWN";
    }
}

// Helper: map OperatorType to string
const char* operator_to_string(OperatorType op) {
    switch(op) {
        case OT_PLUS: return "+";
        case OT_MINUS: return "-";
        case OT_MULTIPLY: return "*";
        case OT_DIVIDE: return "/";
        case OT_EQUAL: return "==";
        case OT_NOT_EQUAL: return "!=";
        case OT_LESS: return "<";
        case OT_LESS_EQUAL: return "<=";
        case OT_GREATER: return ">";
        case OT_GREATER_EQUAL: return ">=";
        case OT_ASSIGN: return "=";
        default: return "?";
    }
}

// Print input with all tokens highlighted
void print_input_highlighted(const std::string& input, const std::vector<std::string>& tokens, size_t current_idx) {
    std::string highlighted;
    size_t pos = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        size_t token_pos = input.find(tokens[i], pos);
        if (token_pos == std::string::npos) continue;
        highlighted += input.substr(pos, token_pos - pos);
        if (i == current_idx)
            highlighted += RED BOLD + tokens[i] + RESET;
        else
            highlighted += tokens[i];
        pos = token_pos + tokens[i].length();
    }
    highlighted += input.substr(pos);
    std::cout << highlighted << std::endl;
}

// Helper: map KeywordType to string
std::string keyword_to_string(KeywordType kw) {
    switch(kw) {
        case KT_IF: return "if";
        case KT_ELSE: return "else";
        case KT_WHILE: return "while";
        case KT_RETURN: return "return";
        case KT_FOR: return "for";
        case KT_CLASS: return "class";
        case KT_IS: return "is";
        case KT_NULL: return "null";
        case KT_VAR: return "var";
        case KT_IMPORT: return "import";
        case KT_STATIC: return "static";
        case KT_NUM: return "num";
        case KT_STRING: return "string";
        case KT_NULLTYPE: return "nulltype";
        default: return "unknown";
    }
}

// Escape special characters for display
std::string escape_for_display(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch(c) {
            case '\n': out += "\\n"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    return out;
}

// Get string representation of token value
std::string token_value_string(const Token& token) {
    std::ostringstream oss;
    switch(token.type) {
        case TT_INT_LITERAL:
            return std::to_string((int)token.Data.num_value);
        case TT_FLOAT_LITERAL:
            oss << token.Data.num_value;
            return oss.str();  // automaticky odstraní zbytečné nuly
        case TT_STRING_LITERAL:
        case TT_ID:
            return token.Data.str_value ? token.Data.str_value : "";
        case TT_KEYWORD:
            return keyword_to_string(token.Data.keyword);
        case TT_OPERATOR:
            return operator_to_string(token.Data.operator_type);
        case TT_SYMBOL:
            switch(token.Data.symbol) {
            case ST_LPAREN: return "(";
            case ST_RPAREN: return ")";
            case ST_LBRACE: return "{";
            case ST_RBRACE: return "}";
            case ST_COMMA: return ",";
            case ST_DOT: return ".";
            case ST_SEMICOLON: return ";";
            case ST_COLON: return ":";
            default: return "?";
            }
        case TT_BOOLEAN:
            return token.Data.bool_value ? "true" : "false";
        case TT_EOL:
            return "\\n";
        case TT_EOF:
            return "EOF";
        default:
            return "";
    }
}

// ------------------------------------------------------------------------
// Test 1: simple string, comments, integers, operators, EOF
// ------------------------------------------------------------------------
TEST(ScannerHighlightTest, BasicTokens) {
    const char* input_text = "\"hello\" //comment\n2 /* multi\nline */ + 3\n";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    Token token;

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_STRING_LITERAL, "hello"},
        {TT_INT_LITERAL, "2"},
        {TT_OPERATOR, "+"},
        {TT_INT_LITERAL, "3"},
        {TT_EOL, ""},
        {TT_EOF, ""}
    };

    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : escape_for_display(exp.expected_value));

    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: " << expected_tokens[i].expected_value << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 2: operators with highlighted output
// ------------------------------------------------------------------------
TEST(ScannerOperators, HighlightedOperators) {
    const char* input_text = "+ - * / = == != < <= > >=";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_OPERATOR, "+"},
        {TT_OPERATOR, "-"},
        {TT_OPERATOR, "*"},
        {TT_OPERATOR, "/"},
        {TT_OPERATOR, "="},
        {TT_OPERATOR, "=="},
        {TT_OPERATOR, "!="},
        {TT_OPERATOR, "<"},
        {TT_OPERATOR, "<="},
        {TT_OPERATOR, ">"},
        {TT_OPERATOR, ">="},
        {TT_EOF, ""}
    };

    // Pre-build token string values for highlighting
    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens) {
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);
    }

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: operator " << expected_tokens[i].expected_value << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 3: symbols with highlighted output (corrected)
// ------------------------------------------------------------------------
TEST(ScannerSymbols, HighlightedSymbols) {
    const char* input_text = "(:){}.,;";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    // POZOR: pořadí přesně odpovídá vstupu
    std::vector<ExpectedToken> expected_tokens = {
        {TT_SYMBOL, "("}, {TT_SYMBOL, ":"},
        {TT_SYMBOL, ")"}, {TT_SYMBOL, "{"},
        {TT_SYMBOL, "}"}, {TT_SYMBOL, "."},
        {TT_SYMBOL, ","}, {TT_SYMBOL, ";"},
        {TT_EOF, ""}
    };

    // Připravujeme token_strings pro zvýraznění
    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        // Převod tokenu na string hodnotu
        std::string actual_value;
        if (token.type == TT_SYMBOL) {
            switch (token.Data.symbol) {
                case ST_LPAREN: actual_value = "("; break;
                case ST_RPAREN: actual_value = ")"; break;
                case ST_LBRACE: actual_value = "{"; break;
                case ST_RBRACE: actual_value = "}"; break;
                case ST_COMMA: actual_value = ","; break;
                case ST_DOT: actual_value = "."; break;
                case ST_SEMICOLON: actual_value = ";"; break;
                case ST_COLON: actual_value = ":"; break;
                default: actual_value = "?"; break;
            }
        }

        // Zvýraznění aktuálního tokenu
        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: " << expected_tokens[i].expected_value << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }

        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 4: keywords with highlighted output
// ------------------------------------------------------------------------
TEST(ScannerKeywords, HighlightedKeywords) {
    const char* input_text = "if else while return for class is null var import static num string nulltype";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_KEYWORD, "if"}, {TT_KEYWORD, "else"}, {TT_KEYWORD, "while"}, {TT_KEYWORD, "return"}, {TT_KEYWORD, "for"},
        {TT_KEYWORD, "class"}, {TT_KEYWORD, "is"}, {TT_KEYWORD, "null"}, {TT_KEYWORD, "var"}, {TT_KEYWORD, "import"},
        {TT_KEYWORD, "static"}, {TT_KEYWORD, "num"}, {TT_KEYWORD, "string"}, {TT_KEYWORD, "nulltype"},
        {TT_EOF, ""}
    };

    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: " << expected_tokens[i].expected_value << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 5: integer and float literals with whitespace
// ------------------------------------------------------------------------
TEST(ScannerNumbers, HighlightedNumbers) {
    const char* input_text = "123 4.56 789";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_INT_LITERAL, "123"}, {TT_FLOAT_LITERAL, "4.56"}, {TT_INT_LITERAL, "789"}, {TT_EOF, ""}
    };

    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: " << expected_tokens[i].expected_value << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 6: string literals with escape sequences
// ------------------------------------------------------------------------
TEST(ScannerStrings, HighlightedStrings) {
    const char* input_text = "\"hello\\nworld\" \"tab\\tchar\"";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_STRING_LITERAL, "hello\nworld"},
        {TT_STRING_LITERAL, "tab\tchar"},
        {TT_EOF, ""}
    };

    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: string literal" << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}

// ------------------------------------------------------------------------
// Test 7: EOL handling
// ------------------------------------------------------------------------
TEST(ScannerEOL, HighlightedEOL) {
    const char* input_text = "a\nb\nc";
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    struct ExpectedToken {
        TokenType type;
        std::string expected_value;
    };

    std::vector<ExpectedToken> expected_tokens = {
        {TT_ID, "a"},
        {TT_EOL, "\\n"},
        {TT_ID, "b"},
        {TT_EOL, "\\n"},
        {TT_ID, "c"},
        {TT_EOF, ""}
    };

    std::vector<std::string> token_strings;
    for (const auto& exp : expected_tokens)
        token_strings.push_back(exp.expected_value.empty() ? "EOF" : exp.expected_value);

    Token token;
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK);

        std::string actual_value = token_value_string(token);

        std::cout << "Input: ";
        print_input_highlighted(input_text, token_strings, i);

        std::cout << "Description: " << (expected_tokens[i].type == TT_EOL ? "EOL" : "ID") << std::endl;
        std::cout << "Token type: " << token_type_to_string(token.type)
                  << " (expected " << token_type_to_string(expected_tokens[i].type) << ")" << std::endl;

        if (!expected_tokens[i].expected_value.empty()) {
            std::cout << "Value: " << RED << actual_value << RESET
                      << " (expected " << GREEN << expected_tokens[i].expected_value << RESET << ")" << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}
