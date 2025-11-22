//
// Created by filipv on 10.11.25.
//

#include "expression_parsing_test_base.h"

void ExpressionParsingTestBase::SetUp() {
    g_expression_var_defined_check = false;
    list_init(&tokens, DLL_TYPE_TOKEN);
    parser = init_parser(tokens);
}

void ExpressionParsingTestBase::TearDown() {
    parser_destroy(parser);
}