//
// Created by filipv on 10.11.25.
//

#include "expression_parsing_test_base.h"

void ExpressionParsingTestBase::SetUp() {
    list_init(&tokens, DLL_TYPE_TOKEN);
    parser = init_parser(tokens);
}

void ExpressionParsingTestBase::TearDown() {
    parser_destroy(parser);
}