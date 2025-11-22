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
#include <functional>

extern "C" {
#include "scanner.h"
#include "types/token.h"
#include "error_codes.h"
}

// ANSI escape codes
#define CYAN    "\033[36m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define BLUE    "\033[34m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

// Helper: create a FILE* from string
FILE* fmemopen_wrapper(const char* str) {
#if defined(_WIN32) || defined(_MSC_VER)
    // Windows does not have fmemopen, use tmpfile workaround
    FILE* tmp = std::tmpfile();
    if (!tmp) return nullptr;

    std::fwrite(str, 1, std::strlen(str), tmp);
    std::rewind(tmp);

    return tmp;
#else
    return fmemopen((void*)str, strlen(str), "r");
#endif
}

struct ExpectedToken {
    TokenType type;
    std::string expected_value;
};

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
        case OT_IS: return "is";
        default: return "?";
    }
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
        case KT_NULL: return "null";
        case KT_VAR: return "var";
        case KT_IMPORT: return "import";
        case KT_STATIC: return "static";
        case KT_IFJ: return "Ifj";
        case KT_NUM: return "num";
        case KT_STRING: return "string";
        case KT_NULLTYPE: return "nulltype";
        default: return "unknown";
    }
}

// Get string representation of token value
std::string token_value_string(const Token& token) {
    std::ostringstream oss;
    switch(token.type) {
        case TT_INT_LITERAL:
            return std::to_string((int)token.Data.num_value);
        case TT_FLOAT_LITERAL:
            oss << token.Data.num_value;
            return oss.str();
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

// Escape special characters for display
std::string escape_for_display(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch(c) {
            case '\n': out += std::string(CYAN) + "\\n" + std::string(GREEN); break;
            case '\t': out += std::string(CYAN) + "\\t" + std::string(GREEN); break;
            case '\r': out += std::string(CYAN) + "\\r" + std::string(GREEN); break;
            case '\\': out += std::string(CYAN) + "\\\\" + std::string(GREEN); break;
            case '"':  out += std::string(CYAN) + "\\\"" + std::string(GREEN); break;
            case '\'': out += std::string(CYAN) + "\\'" + std::string(GREEN); break;
            default: out += c; break;
        }
    }
    return out;
}

// Print input with all tokens highlighted
void print_input_highlighted(const std::string& input, const std::vector<std::string>& tokens, size_t current_idx) {
    std::string highlighted;
    size_t pos = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].empty()) continue;
        size_t token_pos = input.find(tokens[i], pos);
        if (token_pos == std::string::npos) continue;
        highlighted += input.substr(pos, token_pos - pos);
        if (i == current_idx) highlighted += std::string(RED) + std::string(BOLD) + tokens[i] + std::string(RESET);
        else highlighted += tokens[i];
        pos = token_pos + tokens[i].length();
    }
    highlighted += input.substr(pos);
    std::cout << highlighted << std::endl;
}

// +----------------------------------------------------------------------+
// |                     REFACTORED HELPER FUNCTION                       |
// +----------------------------------------------------------------------+
void run_scanner_test(
    const char* input_text,
    const std::vector<ExpectedToken>& expected_tokens,
    const std::vector<std::string>& highlight_strings,
    const std::function<std::string(const ExpectedToken&)>& get_description) {

    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    Token token = {};
    for (size_t i = 0; i < expected_tokens.size(); ++i) {
        int status = get_next_token(&token);
        ASSERT_EQ(status, OPERATION_OK) << "get_next_token failed for token " << i;

        const auto& expected = expected_tokens[i];
        std::string actual_value = token_value_string(token);
        const char* actual_type_str = token_type_to_string(token.type);
        const char* expected_type_str = token_type_to_string(expected.type);

        ASSERT_STREQ(actual_type_str, expected_type_str) << "Type mismatch for token #" << i;

        if (expected.type != TT_EOF && expected.type != TT_EOL) {
            ASSERT_EQ(actual_value, expected.expected_value) << "Value mismatch for token #" << i;
        }

        std::cout << "Input: ";
        print_input_highlighted(input_text, highlight_strings, i);

        std::cout << "Description: " << get_description(expected) << std::endl;
        std::cout << "Token type: " << GREEN << actual_type_str << RESET << std::endl;

        if (token.type != TT_EOF && token.type != TT_EOL) {
            std::cout << "Value: " << GREEN << escape_for_display(actual_value) << RESET << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;
    }

    scanner_close();
    fclose(file);
}


// ------------------------------------------------------------------------
// Test 1: simple string, comments, integers, operators, EOF
// ------------------------------------------------------------------------
TEST(ScannerHighlightTest, BasicTokens) {
    const char* input_text = "\"hello\" //comment\n2 /* multi\nline */ + 3\n";
    std::vector<ExpectedToken> expected = {
        {TT_STRING_LITERAL, "hello"}, {TT_EOL, "\\n"}, {TT_INT_LITERAL, "2"},
        {TT_OPERATOR, "+"}, {TT_INT_LITERAL, "3"}, {TT_EOL, "EOL"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"\"hello\"", "\n", "2", "+", "3", "\n"};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return t.expected_value; });
}


// ------------------------------------------------------------------------
// Test 2: operators with highlighted output
// ------------------------------------------------------------------------
TEST(ScannerOperators, HighlightedOperators) {
    const char* input_text = "+ - * / = == != < <= > >= is";
    std::vector<ExpectedToken> expected = {
        {TT_OPERATOR, "+"}, {TT_OPERATOR, "-"}, {TT_OPERATOR, "*"}, {TT_OPERATOR, "/"},
        {TT_OPERATOR, "="}, {TT_OPERATOR, "=="}, {TT_OPERATOR, "!="}, {TT_OPERATOR, "<"},
        {TT_OPERATOR, "<="}, {TT_OPERATOR, ">"}, {TT_OPERATOR, ">="}, {TT_OPERATOR, "is"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"+", "-", "*", "/", "=", "==", "!=", "<", "<=", ">", ">=", "is"};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return "operator " + t.expected_value; });
}


// ------------------------------------------------------------------------
// Test 3: symbols with highlighted output
// ------------------------------------------------------------------------
TEST(ScannerSymbols, HighlightedSymbols) {
    const char* input_text = "(:){}.,;";
    std::vector<ExpectedToken> expected = {
        {TT_SYMBOL, "("}, {TT_SYMBOL, ":"}, {TT_SYMBOL, ")"}, {TT_SYMBOL, "{"},
        {TT_SYMBOL, "}"}, {TT_SYMBOL, "."}, {TT_SYMBOL, ","}, {TT_SYMBOL, ";"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"(", ":", ")", "{", "}", ".", ",", ";"};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return "symbol " + t.expected_value; });
}


// ------------------------------------------------------------------------
// Test 4: keywords with highlighted output
// ------------------------------------------------------------------------
TEST(ScannerKeywords, HighlightedKeywords) {
    const char* input_text = "if else while return for class null var import static num string nulltype";
    std::vector<ExpectedToken> expected = {
        {TT_KEYWORD, "if"}, {TT_KEYWORD, "else"}, {TT_KEYWORD, "while"}, {TT_KEYWORD, "return"}, {TT_KEYWORD, "for"},
        {TT_KEYWORD, "class"}, {TT_KEYWORD, "null"}, {TT_KEYWORD, "var"}, {TT_KEYWORD, "import"},
        {TT_KEYWORD, "static"}, {TT_KEYWORD, "num"}, {TT_KEYWORD, "string"}, {TT_KEYWORD, "nulltype"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {
        "if", "else", "while", "return", "for", "class", "null", "var", "import", "static", "num", "string", "nulltype"
    };
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return "keyword " + t.expected_value; });
}


// ------------------------------------------------------------------------
// Test 5: integer and float literals with whitespace
// ------------------------------------------------------------------------
TEST(ScannerNumbers, HighlightedNumbers) {
    const char* input_text = "123 4.56 789";
    std::vector<ExpectedToken> expected = {
        {TT_INT_LITERAL, "123"}, {TT_FLOAT_LITERAL, "4.56"}, {TT_INT_LITERAL, "789"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"123", "4.56", "789"};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return t.expected_value; });
}


// ------------------------------------------------------------------------
// Test 6: string literals with escape sequences
// ------------------------------------------------------------------------
TEST(ScannerStrings, HighlightedStrings) {
    const char* input_text = "\"hello\\nworld\" \"tab\\tchar\"";
    std::vector<ExpectedToken> expected = {
        {TT_STRING_LITERAL, "hello\nworld"}, {TT_STRING_LITERAL, "tab\tchar"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"\"hello\\nworld\"", "\"tab\\tchar\""};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){ return "string literal"; });
}


// ------------------------------------------------------------------------
// Test 7: EOL handling
// ------------------------------------------------------------------------
TEST(ScannerEOL, HighlightedEOL) {
    const char* input_text = "a\nb\nc";
    std::vector<ExpectedToken> expected = {
        {TT_ID, "a"}, {TT_EOL, "\\n"}, {TT_ID, "b"}, {TT_EOL, "\\n"}, {TT_ID, "c"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {"a", "\n", "b", "\n", "c"};
    run_scanner_test(input_text, expected, highlights, [](const ExpectedToken& t){
        return t.type == TT_EOL ? "EOL" : "ID " + t.expected_value;
    });
}


// ------------------------------------------------------------------------
// Test 8: Advanced test for the tokens_to_list function
// ------------------------------------------------------------------------
TEST(ScannerListConversion, FullTokenListVerification) {
    const char* input_text = "var counter = 10\nif counter > 5.0 {\n  counter = counter - 1\n}";
    std::vector<ExpectedToken> expected = {
        {TT_KEYWORD, "var"}, {TT_ID, "counter"}, {TT_OPERATOR, "="}, {TT_INT_LITERAL, "10"}, {TT_EOL, "\\n"},
        {TT_KEYWORD, "if"}, {TT_ID, "counter"}, {TT_OPERATOR, ">"}, {TT_FLOAT_LITERAL, "5"}, {TT_SYMBOL, "{"},
        {TT_EOL, "\\n"}, {TT_ID, "counter"}, {TT_OPERATOR, "="}, {TT_ID, "counter"}, {TT_OPERATOR, "-"},
        {TT_INT_LITERAL, "1"}, {TT_EOL, "\\n"}, {TT_SYMBOL, "}"}, {TT_EOF, "EOF"}
    };
    std::vector<std::string> highlights = {
        "var", "counter", "=", "10", "\n", "if", "counter", ">", "5.0", "{", "\n",
        "counter", "=", "counter", "-", "1", "\n", "}"
    };

    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);
    ListPtr token_list = tokens_to_list();
    ASSERT_NE(token_list, nullptr) << "The tokens_to_list() function returned NULL";
    ASSERT_EQ(token_list->count, expected.size()) << "The number of tokens in the list does not match.";

    list_first(token_list);
    for (size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(list_is_active(token_list)) << "The list ended sooner than expected.";
        TokenPtr current_token = (TokenPtr)list_get_data(token_list);
        ASSERT_NE(current_token, nullptr);

        const auto& exp = expected[i];
        std::string actual_value = token_value_string(*current_token);
        const char* actual_type_str = token_type_to_string(current_token->type);
        const char* expected_type_str = token_type_to_string(exp.type);

        ASSERT_STREQ(actual_type_str, expected_type_str) << "Token type mismatch at index " << i;
        if (exp.type != TT_EOF && exp.type != TT_EOL) {
            ASSERT_EQ(actual_value, exp.expected_value) << "Token value mismatch at index " << i;
        }

        std::cout << "Input: ";
        print_input_highlighted(input_text, highlights, i);
        std::cout << "Description: Verifying token from list at index " << i << std::endl;
        std::cout << "Token type: " << GREEN << actual_type_str << RESET << std::endl;
        if (current_token->type != TT_EOF && current_token->type != TT_EOL) {
            std::cout << "Value: " << GREEN << escape_for_display(actual_value) << RESET << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;

        list_next(token_list);
    }
    list_free(token_list);
    scanner_close();
    fclose(file);
}


// ------------------------------------------------------------------------
// Test 9: Verification of built-in function calls (Ifj namespace)
// ------------------------------------------------------------------------
TEST(ScannerListConversion, BuiltinFunctionCalls) {
    // 1. Prepare an input text that uses built-in functions
    const char* input_text = "var name = \"World\"\n"
                             "var len = Ifj.length(name)\n"
                             "Ifj.write(Ifj.substring(\"Hello\", 0, 4))";

    // 2. Prepare the exact sequence of tokens we expect in the list
    std::vector<ExpectedToken> expected = {
        // var name = "World"
        {TT_KEYWORD, "var"},
        {TT_ID, "name"},
        {TT_OPERATOR, "="},
        {TT_STRING_LITERAL, "World"},
        {TT_EOL, "\\n"},
        // var len = Ifj.length(name)
        {TT_KEYWORD, "var"},
        {TT_ID, "len"},
        {TT_OPERATOR, "="},
        {TT_KEYWORD, "Ifj"},
        {TT_SYMBOL, "."},
        {TT_ID, "length"},
        {TT_SYMBOL, "("},
        {TT_ID, "name"},
        {TT_SYMBOL, ")"},
        {TT_EOL, "\\n"},
        // Ifj.write(Ifj.substring("Hello", 0, 4))
        {TT_KEYWORD, "Ifj"},
        {TT_SYMBOL, "."},
        {TT_ID, "write"},
        {TT_SYMBOL, "("},
        {TT_KEYWORD, "Ifj"},
        {TT_SYMBOL, "."},
        {TT_ID, "substring"},
        {TT_SYMBOL, "("},
        {TT_STRING_LITERAL, "Hello"},
        {TT_SYMBOL, ","},
        {TT_INT_LITERAL, "0"},
        {TT_SYMBOL, ","},
        {TT_INT_LITERAL, "4"},
        {TT_SYMBOL, ")"},
        {TT_SYMBOL, ")"},
        {TT_EOF, "EOF"} // The list must end with an EOF token
    };

    // 3. Prepare strings for the highlight function
    std::vector<std::string> highlights = {
        "var", "name", "=", "\"World\"", "\n", "var", "len", "=", "Ifj", ".", "length", "(", "name", ")", "\n",
        "Ifj", ".", "write", "(", "Ifj", ".", "substring", "(", "\"Hello\"", ",", "0", ",", "4", ")", ")"
    };

    // 4. Initialize the scanner and call the function under test
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    ListPtr token_list = tokens_to_list();

    // 5. Perform the checks
    ASSERT_NE(token_list, nullptr) << "The tokens_to_list() function returned NULL";
    ASSERT_EQ(token_list->count, expected.size()) << "The number of tokens in the list does not match.";

    list_first(token_list);
    for (size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(list_is_active(token_list)) << "The list ended sooner than expected.";
        TokenPtr current_token = (TokenPtr)list_get_data(token_list);
        ASSERT_NE(current_token, nullptr);

        const auto& exp = expected[i];
        std::string actual_value = token_value_string(*current_token);
        const char* actual_type_str = token_type_to_string(current_token->type);
        const char* expected_type_str = token_type_to_string(exp.type);

        ASSERT_STREQ(actual_type_str, expected_type_str) << "Token type mismatch at index " << i;
        if (exp.type != TT_EOF && exp.type != TT_EOL) {
            ASSERT_EQ(actual_value, exp.expected_value) << "Token value mismatch at index " << i;
        }

        std::cout << "Input: ";
        print_input_highlighted(input_text, highlights, i);
        std::cout << "Description: Verifying token from list at index " << i << std::endl;
        std::cout << "Token type: " << GREEN << actual_type_str << RESET << std::endl;
        if (current_token->type != TT_EOF && current_token->type != TT_EOL) {
            std::cout << "Value: " << GREEN << escape_for_display(actual_value) << RESET << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;

        list_next(token_list);
    }

    // 6. Clean up
    list_free(token_list);
    scanner_close();
    fclose(file);
}


// ------------------------------------------------------------------------
// Test 10: Verification of EOL merging (Final Logic)
// Description: This test verifies that whitespace, newlines, and comments
//              are correctly merged into a single EOL token between statements,
//              and that leading EOLs are correctly ignored.
// ------------------------------------------------------------------------
TEST(ScannerListConversion, EOLMergingFinal) {
    // 1. Prepare an input text with various EOL and comment scenarios
    const char* input_text = "\n\nvar x = 1\n\n\n// A comment followed by newlines\n\nvar y = 2\n";

    // 2. Prepare the expected sequence of tokens based on the final robust logic.
    std::vector<ExpectedToken> expected = {
        // Initial '\n\n' are ignored.
        {TT_KEYWORD, "var"},
        {TT_ID, "x"},
        {TT_OPERATOR, "="},
        {TT_INT_LITERAL, "1"},
        {TT_EOL, "\\n"},           // The entire block of EOLs and comments after '1' merges into ONE EOL.
        {TT_KEYWORD, "var"},
        {TT_ID, "y"},
        {TT_OPERATOR, "="},
        {TT_INT_LITERAL, "2"},
        {TT_EOL, "\\n"},           // The single EOL at the end is kept.
        {TT_EOF, "EOF"}
    };

    // 3. Prepare strings for the highlight function.
    std::vector<std::string> highlights = {
        "var",
        "x",
        "=",
        "1",
        "\n\n\n// A comment followed by newlines\n\n", // This whole block generates the single EOL
        "var",
        "y",
        "=",
        "2",
        "\n"
    };

    // 4. Initialize the scanner and call the function under test
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);

    ListPtr token_list = tokens_to_list();

    // 5. Perform the checks
    ASSERT_NE(token_list, nullptr) << "The tokens_to_list() function returned NULL";
    ASSERT_EQ(token_list->count, expected.size()) << "The number of tokens in the list does not match.";

    list_first(token_list);
    for (size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(list_is_active(token_list)) << "The list ended sooner than expected.";
        TokenPtr current_token = (TokenPtr)list_get_data(token_list);
        ASSERT_NE(current_token, nullptr);

        const auto& exp = expected[i];
        std::string actual_value = token_value_string(*current_token);
        const char* actual_type_str = token_type_to_string(current_token->type);
        const char* expected_type_str = token_type_to_string(exp.type);

        ASSERT_STREQ(actual_type_str, expected_type_str) << "Token type mismatch at index " << i;
        if (exp.type != TT_EOF && exp.type != TT_EOL) {
            ASSERT_EQ(actual_value, exp.expected_value) << "Token value mismatch at index " << i;
        }

        std::cout << "Input: ";
        print_input_highlighted(input_text, highlights, i);

        std::cout << "Description: Verifying token from list at index " << i << std::endl;
        std::cout << "Token type: " << GREEN << actual_type_str << RESET << std::endl;
        if (current_token->type != TT_EOF && current_token->type != TT_EOL) {
            std::cout << "Value: " << GREEN << escape_for_display(actual_value) << RESET << std::endl;
        } else if (current_token->type == TT_EOL) {
            std::cout << "Value: " << CYAN << "\\n" << RESET << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;

        list_next(token_list);
    }

    // 6. Clean up
    list_free(token_list);
    scanner_close();
    fclose(file);
}


// ------------------------------------------------------------------------
// Test 11: Verification of advanced EOL handling based on user rules
// Author: Infrodosiron
// Date: 2025-11-18
// Description: This test checks for specific EOL handling rules:
//              - EOL at the start is IGNORED.
//              - EOL after ',', '.', and most operators is IGNORED.
//              - EOL after '(', '=' is KEPT.
//              - EOL before EOF is KEPT.
// ------------------------------------------------------------------------
TEST(ScannerListConversion, AdvancedEOLHandling) {
    // 1. Prepare input text covering all specified EOL scenarios
    const char* input_text = "\n\nvar a = \n10\nvar b = a + \n20\nIfj.write(b)\n\n";

    // 2. Prepare the expected token sequence based on the final rules
    std::vector<ExpectedToken> expected = {
        // Initial '\n\n' is ignored.
        {TT_KEYWORD, "var"},
        {TT_ID, "a"},
        {TT_OPERATOR, "="},
        {TT_EOL, "\\n"},           // EOL after '=' is KEPT.
        {TT_INT_LITERAL, "10"},
        {TT_EOL, "\\n"},           // EOL after a literal is KEPT.
        {TT_KEYWORD, "var"},
        {TT_ID, "b"},
        {TT_OPERATOR, "="},
        {TT_ID, "a"},
        {TT_OPERATOR, "+"},
        // EOL after '+' is IGNORED.
        {TT_INT_LITERAL, "20"},
        {TT_EOL, "\\n"},           // EOL after a literal is KEPT.
        {TT_KEYWORD, "Ifj"},
        {TT_SYMBOL, "."},
        // EOL after '.' would be ignored.
        {TT_ID, "write"},
        {TT_SYMBOL, "("},
        // EOL after '(' would be KEPT.
        {TT_ID, "b"},
        {TT_SYMBOL, ")"},
        {TT_EOL, "\\n"},           // Final '\n\n' before EOF is now KEPT.
        {TT_EOF, "EOF"}
    };

    // 3. Prepare strings for the highlight function
    std::vector<std::string> highlights = {
        "var", "a", "=", "\n", "10", "\n", "var", "b", "=", "a", "+", "20", "\n",
        "Ifj", ".", "write", "(", "b", ")", "\n\n"
    };

    // 4. Initialize scanner and get the token list
    FILE* file = fmemopen_wrapper(input_text);
    ASSERT_NE(file, nullptr);
    ASSERT_EQ(scanner_init(file), OPERATION_OK);
    ListPtr token_list = tokens_to_list();

    // 5. Perform checks
    ASSERT_NE(token_list, nullptr) << "The tokens_to_list() function returned NULL";
    ASSERT_EQ(token_list->count, expected.size()) << "The number of tokens in the list does not match.";

    list_first(token_list);
    for (size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(list_is_active(token_list)) << "The list ended sooner than expected.";
        TokenPtr current_token = (TokenPtr)list_get_data(token_list);
        ASSERT_NE(current_token, nullptr);

        const auto& exp = expected[i];
        std::string actual_value = token_value_string(*current_token);
        const char* actual_type_str = token_type_to_string(current_token->type);

        ASSERT_STREQ(actual_type_str, token_type_to_string(exp.type)) << "Token type mismatch at index " << i;
        if (exp.type != TT_EOF && exp.type != TT_EOL) {
            ASSERT_EQ(actual_value, exp.expected_value) << "Token value mismatch at index " << i;
        }

        std::cout << "Input: ";
        print_input_highlighted(input_text, highlights, i);
        std::cout << "Description: Verifying token from list at index " << i << std::endl;
        std::cout << "Token type: " << GREEN << actual_type_str << RESET << std::endl;
        if (current_token->type != TT_EOF && current_token->type != TT_EOL) {
            std::cout << "Value: " << GREEN << escape_for_display(actual_value) << RESET << std::endl;
        } else if (current_token->type == TT_EOL) {
            std::cout << "Value: " << CYAN << "\\n" << RESET << std::endl;
        }
        std::cout << BLUE "------------------------------------" RESET << std::endl;

        list_next(token_list);
    }

    // 6. Clean up
    list_free(token_list);
    scanner_close();
    fclose(file);
}