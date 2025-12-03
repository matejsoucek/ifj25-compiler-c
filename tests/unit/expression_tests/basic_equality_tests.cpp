//
// Created by filipv on 10.11.25.
//
#include <gtest/gtest.h>
#include "expression_parsing_test_base.h"

extern "C" {
    #include "../../../src/list.h"
#include "../../../src/parser-token.h"
#include "../../../src/parser.h"
#include "../../../src/precedence_analysis.h"
#include "error_codes.h"
}

class BasicEqualityTests : public ExpressionParsingTestBase { };

TEST_F(BasicEqualityTests, SimpleNotEqualWithStrings) {
    // test expression: "hello" != "world"

    // create tokens
    auto token_hello = token_init_string(1, "hello");
    auto token_world = token_init_string(1, "world");
    auto op_ne = token_init_operator(1, OT_NOT_EQUAL);

    // put tokens to the list: "hello" != "world"
    list_append(parser->tokens, token_hello);
    list_append(parser->tokens, op_ne);
    list_append(parser->tokens, token_world);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *             Root(!=)
     *             /    \
     *  Left("hello")   Right("world")
     */

    // root node (!=)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_NOT_EQUAL);

    // root->left ("hello")
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, STRING);
    ASSERT_STREQ(tree->left->data.str_value, "hello");

    // root->right ("world")
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, STRING);
    ASSERT_STREQ(tree->right->data.str_value, "world");
}

TEST_F(BasicEqualityTests, EqualityVsArithmeticPrecedence) {
    // test expression: 1 + a * 3 == 7

    // create tokens
    auto token1 = token_init_int_literal(1, 1);
    auto token2 = token_init_id(1, "a");
    auto token3 = token_init_int_literal(1, 3);
    auto token7 = token_init_int_literal(1, 7);
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto op_mul = token_init_operator(1, OT_MULTIPLY);
    auto op_eq = token_init_operator(1, OT_EQUAL);

    // put tokens to the list: 1 + a * 3 == 7
    list_append(parser->tokens, token1);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, op_mul);
    list_append(parser->tokens, token3);
    list_append(parser->tokens, op_eq);
    list_append(parser->tokens, token7);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *           Root(==)
     *           /    \
     *     Left(+)    Right(7)
     *     /    \
     * Left(1)  Right(*)
     *          /    \
     *    Left(a)    Right(3)
     */

    // root node (==)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_EQUAL);

    // root->right (7)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_INT);
    ASSERT_EQ(tree->right->data.num_value, 7);

    // root->left (+)
    auto plus_node = tree->left;
    ASSERT_NE(plus_node, nullptr);
    ASSERT_EQ(plus_node->type, OPERATOR);
    ASSERT_EQ(plus_node->data.operator_type, OT_PLUS);

    // + -> left (1)
    ASSERT_NE(plus_node->left, nullptr);
    ASSERT_EQ(plus_node->left->type, NUMBER_INT);
    ASSERT_EQ(plus_node->left->data.num_value, 1);

    // + -> right (*)
    auto mul_node = plus_node->right;
    ASSERT_NE(mul_node, nullptr);
    ASSERT_EQ(mul_node->type, OPERATOR);
    ASSERT_EQ(mul_node->data.operator_type, OT_MULTIPLY);

    // * -> left (a)
    ASSERT_NE(mul_node->left, nullptr);
    ASSERT_EQ(mul_node->left->type, VARIABLE);
    ASSERT_STREQ(mul_node->left->data.var_name, "a");

    // * -> right (3)
    ASSERT_NE(mul_node->right, nullptr);
    ASSERT_EQ(mul_node->right->type, NUMBER_INT);
    ASSERT_EQ(mul_node->right->data.num_value, 3);
}

TEST_F(BasicEqualityTests, EqualityAssociativity) {
    // test expression: a == b != c

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto token_b = token_init_id(1, "b");
    auto token_c = token_init_id(1, "c");
    auto op_eq = token_init_operator(1, OT_EQUAL);
    auto op_ne = token_init_operator(1, OT_NOT_EQUAL);

    // put tokens to the list: a == b != c
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_eq);
    list_append(parser->tokens, token_b);
    list_append(parser->tokens, op_ne);
    list_append(parser->tokens, token_c);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *               Root(!=)
     *               /    \
     *       Left(==)      Right(c)
     *        /    \
     *       a      b
     */

    // root node (!=)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_NOT_EQUAL);

    // root->right (c)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "c");

    // root->left (==)
    auto eq_node = tree->left;
    ASSERT_NE(eq_node, nullptr);
    ASSERT_EQ(eq_node->type, OPERATOR);
    ASSERT_EQ(eq_node->data.operator_type, OT_EQUAL);

    // == -> left (a)
    ASSERT_NE(eq_node->left, nullptr);
    ASSERT_EQ(eq_node->left->type, VARIABLE);
    ASSERT_STREQ(eq_node->left->data.var_name, "a");

    // == -> right (b)
    ASSERT_NE(eq_node->right, nullptr);
    ASSERT_EQ(eq_node->right->type, VARIABLE);
    ASSERT_STREQ(eq_node->right->data.var_name, "b");
}