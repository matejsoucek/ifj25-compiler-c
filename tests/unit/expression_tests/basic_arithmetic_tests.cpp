#include <gtest/gtest.h>

#include "expression_parsing_test_base.h"

extern "C" {
#include "../../../src/parser.h"
#include "../../../src/precedence_analysis.h"
#include "error_codes.h"
#include "../../../src/list.h"
#include "../../../src/token.h"
}

class BasicArithmeticTests : public ExpressionParsingTestBase { };

TEST_F(BasicArithmeticTests, BasicAdding) {
    // create tokens
    auto token = token_init_id(1, "a");
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_PLUS);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, operator_token);
    list_append(parser->tokens, token2);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *          Root(+)
     *          /    \
     *    Left(a)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicArithmeticTests, BasicMultiplication) {
    // create tokens
    auto token = token_init_id(1, "a");
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_MULTIPLY);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, operator_token);
    list_append(parser->tokens, token2);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *          Root(*)
     *          /    \
     *    Left(a)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicArithmeticTests, BasicSubtraction) {
    // create tokens
    auto token = token_init_id(1, "a");
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_MINUS);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, operator_token);
    list_append(parser->tokens, token2);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /* the returned tree should look like this
     *          Root(-)
     *          /    \
     *    Left(a)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MINUS);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicArithmeticTests, BasicDivision) {
    // create tokens
    auto token = token_init_float_literal(1, 15.0);
    auto token2 = token_init_id(1, "a");
    auto operator_token = token_init_operator(1, OT_DIVIDE);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, operator_token);
    list_append(parser->tokens, token2);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /* the returned tree should look like this
     *          Root(/)
     *          /    \
     *    Left(15)    Right(a)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_DIVIDE);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->left->data.num_value, 15.0);

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "a");
}

TEST_F(BasicArithmeticTests, BasicAdditionWithVariables) {
    // test expression: a + b

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto token_b = token_init_id(1, "b");
    auto op_plus = token_init_operator(1, OT_PLUS);

    // put tokens to the list: a + b
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token_b);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *      Root(+)
     *      /    \
     *  Left(a)  Right(b)
     */

    // root node (+)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    // root->left (a)
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // root->right (b)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "b");
}