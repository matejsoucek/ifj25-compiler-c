//
// Created by filipv on 10.11.25.
//

#include <gtest/gtest.h>
#include "reducing_expression_test_base.h"

extern "C" {
    #include "../../../../src/list.h"
#include "../../../../src/parser-token.h"
#include "../../../../src/parser.h"
#include "../../../../src/precedence_analysis.h"
}

class BracketsReduceTests : public ReducingExpressionTestBase {};

TEST_F(BracketsReduceTests, ReduceBrackets) {
    // prepare the bracket token
    const auto bracket_token = parser_token_init_terminal(token_init_symbol(1, ST_LPAREN));

    // prepare the non-terminal
    const auto non_terminal = parser_token_init_non_terminal(expression_tree_init(NUMBER_INT));
    non_terminal->data.expr->data.num_value = 1;

    // prepare the closing bracket token
    const auto closing_bracket_token = parser_token_init_terminal(token_init_symbol(1, ST_RPAREN));

    list_append(stack, bracket_token);
    list_append(stack, non_terminal);
    list_append(stack, closing_bracket_token);

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = static_cast<ParserTokenPtr>(stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);
    EXPECT_EQ(tree->type, NUMBER_INT);
    EXPECT_EQ(tree->data.num_value, 1);
}