//
// Created by gamea on 18.11.2025.
//

#include <gtest/gtest.h>

extern "C" {
#include "../src/parser/parser.h"
#include "../src/scanner.h"
#include "codegenerator.h"
#include "print_ast.h"
}

class ParserBasicTests : public ::testing::Test {
protected:
};

TEST_F(ParserBasicTests, code1) {
    const char *test_file = "../tests/unit/parser_tests/code1.wren";

    FILE *input_file = freopen(test_file, "r", stdin);
    ASSERT_NE(input_file, nullptr) << "Failed to open " << test_file;

    scanner_init(stdin);
    ListPtr tokens = tokens_to_list();
    ParserPtr parser = init_parser(tokens);
    int result = parse_program(parser);

    // tests
    EXPECT_EQ(result, 0);
    EXPECT_EQ(parser->ast->main_function->body->first, nullptr);

    // cleaning
    parser_destroy(parser);
    fclose(input_file);
}

TEST_F(ParserBasicTests, code2) {
    const char *test_file = "../tests/unit/parser_tests/code2.wren";

    FILE *input_file = freopen(test_file, "r", stdin);
    ASSERT_NE(input_file, nullptr) << "Failed to open " << test_file;

    scanner_init(stdin);
    ListPtr tokens = tokens_to_list();
    ParserPtr parser = init_parser(tokens);
    int result = parse_program(parser);

    // cleaning
    parser_destroy(parser);
    fclose(input_file);

    EXPECT_EQ(result, 0);
}

TEST_F(ParserBasicTests, code3) {
    const char *test_file = "../tests/unit/parser_tests/code3.wren";

    FILE *input_file = freopen(test_file, "r", stdin);
    ASSERT_NE(input_file, nullptr) << "Failed to open " << test_file;

    scanner_init(stdin);
    ListPtr tokens = tokens_to_list();
    ParserPtr parser = init_parser(tokens);
    int result = parse_program(parser);

    EXPECT_EQ(result, 0);

    //print_ast(parser->ast);

    codegen_program(parser);

    // cleaning
    //parser_destroy(parser);
    fclose(input_file);
}
