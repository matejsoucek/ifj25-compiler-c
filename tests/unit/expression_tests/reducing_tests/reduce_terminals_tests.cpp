#include <gtest/gtest.h>


extern "C" {
    #include "types/list.h"
    #include "types/parser-token.h"
    #include "parser/parser.h"
    #include "parser/precedence_analysis.h"
}

class TerminalReduceTests : public ::testing::Test {
protected:
    ListPtr stack = nullptr;

    void SetUp() override {
        list_init(&stack, DLL_TYPE_PARSER_TOKEN);
    }

    void TearDown() override {
        list_free(stack);
    }
};

TEST_F(TerminalReduceTests, ReduceNumberLiteral) {
    // prepare the stack
    list_append(stack, parser_token_init_bottom());
    list_append(stack, parser_token_init_handle());
    list_append(stack, parser_token_init_terminal(token_init_integer(1, 1.0)));

    // reduce expression
    const int returned = reduce_expression(stack);
    const auto tree = ((ParserTokenPtr)stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);
    EXPECT_EQ(tree->type, NUMBER_INT);
    EXPECT_EQ(tree->data.num_value, 1.0);
}