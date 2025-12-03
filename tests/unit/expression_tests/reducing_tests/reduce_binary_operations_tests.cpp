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

class BinaryOperatorsReduceTests : public ReducingExpressionTestBase {
protected:
    /**
     * prepares and appends tokens to the parsing stack for binary operations
     *
     * @param num1 The first operand for the binary operation
     * @param num2 The second operand for the binary operation
     * @param operator_type The operator type to be used in the binary operation
     */
    void prepare_stack(const double num1, const double num2, OperatorType operator_type) const {
        // prepare the non-terminals
        const auto non_terminal_1 = parser_token_init_non_terminal(expression_tree_init(NUMBER_INT));
        non_terminal_1->data.expr->data.num_value = num1;
        const auto non_terminal_2 = parser_token_init_non_terminal(expression_tree_init(NUMBER_INT));
        non_terminal_2->data.expr->data.num_value = num2;

        // prepare the operation token
        auto operator_token = parser_token_init_terminal(token_init_operator(1, operator_type));

        // add tokens to the stack
        list_append(stack, non_terminal_1);
        list_append(stack, operator_token);
        list_append(stack, non_terminal_2);
    }
};

TEST_F(BinaryOperatorsReduceTests, ReducePlusOperator) {
    prepare_stack(2.0, 3.0, OT_PLUS);

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = static_cast<ParserTokenPtr>(stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);

    // check root node
    EXPECT_EQ(tree->type, OPERATOR);
    EXPECT_EQ(tree->data.operator_type, OT_PLUS);

    // check the left subtree
    const auto left_tree = tree->left;
    EXPECT_EQ(left_tree->type, NUMBER_INT);
    EXPECT_EQ(left_tree->data.num_value, 2.0);

    // check the right subtree
    const auto right_tree = tree->right;
    EXPECT_EQ(right_tree->type, NUMBER_INT);
    EXPECT_EQ(right_tree->data.num_value, 3.0);
}

TEST_F(BinaryOperatorsReduceTests, ReduceMinusOperator) {
    prepare_stack(2.0, 3.0, OT_MINUS);

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = static_cast<ParserTokenPtr>(stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);

    // check root node
    EXPECT_EQ(tree->type, OPERATOR);
    EXPECT_EQ(tree->data.operator_type, OT_MINUS);

    // check the left subtree
    const auto left_tree = tree->left;
    EXPECT_EQ(left_tree->type, NUMBER_INT);
    EXPECT_EQ(left_tree->data.num_value, 2.0);

    // check the right subtree
    const auto right_tree = tree->right;
    EXPECT_EQ(right_tree->type, NUMBER_INT);
    EXPECT_EQ(right_tree->data.num_value, 3.0);
}

TEST_F(BinaryOperatorsReduceTests, ReduceMultiplicationOperator) {
    prepare_stack(2.0, 3.0, OT_MULTIPLY);

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = static_cast<ParserTokenPtr>(stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);

    // check root node
    EXPECT_EQ(tree->type, OPERATOR);
    EXPECT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // check the left subtree
    const auto left_tree = tree->left;
    EXPECT_EQ(left_tree->type, NUMBER_INT);
    EXPECT_EQ(left_tree->data.num_value, 2.0);

    // check the right subtree
    const auto right_tree = tree->right;
    EXPECT_EQ(right_tree->type, NUMBER_INT);
    EXPECT_EQ(right_tree->data.num_value, 3.0);
}

TEST_F(BinaryOperatorsReduceTests, ReduceDivisionOperator) {
    prepare_stack(5.0, 10.0, OT_DIVIDE);

    // reduce expression
    const int returned = reduce_expression(stack, nullptr);
    const auto tree = static_cast<ParserTokenPtr>(stack->last->data)->data.expr;

    // compare results
    EXPECT_EQ(returned, 0);

    // check root node
    EXPECT_EQ(tree->type, OPERATOR);
    EXPECT_EQ(tree->data.operator_type, OT_DIVIDE);

    // check the left subtree
    const auto left_tree = tree->left;
    EXPECT_EQ(left_tree->type, NUMBER_INT);
    EXPECT_EQ(left_tree->data.num_value, 5.0);

    // check the right subtree
    const auto right_tree = tree->right;
    EXPECT_EQ(right_tree->type, NUMBER_INT);
    EXPECT_EQ(right_tree->data.num_value, 10.0);
}