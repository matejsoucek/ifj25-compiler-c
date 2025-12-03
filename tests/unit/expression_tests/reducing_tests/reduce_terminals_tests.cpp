#include <gtest/gtest.h>
#include "reducing_expression_test_base.h"

extern "C" {
    #include "../../../../src/list.h"
#include "../../../../src/parser-token.h"
#include "../../../../src/parser.h"
#include "../../../../src/precedence_analysis.h"
}

class TerminalReduceTests : public ReducingExpressionTestBase { };

TEST_F(TerminalReduceTests, ReduceIntLiteral) {
    list_append(stack, parser_token_init_terminal(token_init_int_literal(1, 1.0)));

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = ((ParserTokenPtr)stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);
    EXPECT_EQ(tree->type, NUMBER_INT);
    EXPECT_EQ(tree->data.num_value, 1.0);
}

TEST_F(TerminalReduceTests, ReduceFloatLiteral) {
    list_append(stack, parser_token_init_terminal(token_init_float_literal(1, 55.0)));

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = ((ParserTokenPtr)stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);
    EXPECT_EQ(tree->type, NUMBER_FLOAT);
    EXPECT_EQ(tree->data.num_value, 55.0);
}

TEST_F(TerminalReduceTests, ReduceStringLiteral) {
    const auto str = "Hello World";
    list_append(stack, parser_token_init_terminal(token_init_string(1, str)));

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = ((ParserTokenPtr)stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);
    EXPECT_EQ(tree->type, STRING);
    EXPECT_EQ(strcmp(tree->data.str_value, str), 0);
}