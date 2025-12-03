//
// Created by filipv on 10.11.25.
//

#include "expression_parsing_test_base.h"

extern "C" {
    #include "../../../src/precedence_analysis.h"
#include "error_codes.h"
}

class BasicRelationTests : public ExpressionParsingTestBase { };

TEST_F(BasicRelationTests, SimpleLessThanWithNumbers) {
    // test expression: 10 < 20

    // create tokens
    auto token10 = token_init_int_literal(1, 10);
    auto token20 = token_init_int_literal(1, 20);
    auto op_less = token_init_operator(1, OT_LESS);

    // put tokens to the list: 10 < 20
    list_append(parser->tokens, token10);
    list_append(parser->tokens, op_less);
    list_append(parser->tokens, token20);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *           Root(<)
     *           /    \
     *     Left(10)  Right(20)
     */

    // root node (<)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_LESS);

    // root->left (10)
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_INT);
    ASSERT_EQ(tree->left->data.num_value, 10);

    // root->right (20)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_INT);
    ASSERT_EQ(tree->right->data.num_value, 20);
}

TEST_F(BasicRelationTests, RelationalVsArithmeticPrecedence) {
    // test expression: a + b >= c - d
    // Precedence: (a + b) >= (c - d)

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto token_b = token_init_id(1, "b");
    auto token_c = token_init_id(1, "c");
    auto token_d = token_init_id(1, "d");
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto op_minus = token_init_operator(1, OT_MINUS);
    auto op_ge = token_init_operator(1, OT_GREATER_EQUAL);

    // put tokens to the list: a + b >= c - d
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token_b);
    list_append(parser->tokens, op_ge);
    list_append(parser->tokens, token_c);
    list_append(parser->tokens, op_minus);
    list_append(parser->tokens, token_d);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *           Root(>=)
     *           /    \
     *      Left(+)   Right(-)
     *      /    \    /    \
     *     a      b  c      d
     */

    // root node (>=)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_GREATER_EQUAL);

    // root->left (+)
    auto plus_node = tree->left;
    ASSERT_NE(plus_node, nullptr);
    ASSERT_EQ(plus_node->type, OPERATOR);
    ASSERT_EQ(plus_node->data.operator_type, OT_PLUS);
    ASSERT_NE(plus_node->left, nullptr);

    ASSERT_EQ(plus_node->left->type, VARIABLE);
    ASSERT_STREQ(plus_node->left->data.var_name, "a");
    ASSERT_NE(plus_node->right, nullptr);
    ASSERT_EQ(plus_node->right->type, VARIABLE);
    ASSERT_STREQ(plus_node->right->data.var_name, "b");

    // root->right (-)
    auto minus_node = tree->right;
    ASSERT_NE(minus_node, nullptr);
    ASSERT_EQ(minus_node->type, OPERATOR);
    ASSERT_EQ(minus_node->data.operator_type, OT_MINUS);

    ASSERT_NE(minus_node->left, nullptr);
    ASSERT_EQ(minus_node->left->type, VARIABLE);
    ASSERT_STREQ(minus_node->left->data.var_name, "c");
    ASSERT_NE(minus_node->right, nullptr);
    ASSERT_EQ(minus_node->right->type, VARIABLE);
    ASSERT_STREQ(minus_node->right->data.var_name, "d");
}