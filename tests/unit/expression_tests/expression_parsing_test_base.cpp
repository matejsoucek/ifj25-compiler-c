//
// Created by filipv on 10.11.25.
//

#include "expression_parsing_test_base.h"

void ExpressionParsingTestBase::SetUp() {
    parser = init_parser();
}

void ExpressionParsingTestBase::TearDown() {
    parser_destroy(parser);
}