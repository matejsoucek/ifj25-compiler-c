#include <gtest/gtest.h>

extern "C" {
    #include "parser/parser.h"
    #include "parser/precedence_analysis.h"
}

class BasicExpressionTests : public ::testing::Test {
protected:
    ParserPtr parser = nullptr;

    void SetUp() override {
        parser = init_parser();
    }

    void TearDown() override {
        parser_destroy(parser);
    }
};

TEST_F(BasicExpressionTests, BasicAdding) {
    // create tokens
    auto token = token_init_float_literal(1, 1.0);
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_PLUS);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens,token);
    list_append(parser->tokens,operator_token);
    list_append(parser->tokens,token2);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    /*
     * the returned tree should look like this
     *          Root(+)
     *          /    \
     *    Left(1)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->left->data.num_value, 1.0);

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicExpressionTests, BasicMultiplication) {
    // create tokens
    auto token = token_init_float(1, 2.0);
    auto token2 = token_init_float(1, 3.0);
    auto token = token_init_float_literal(1, 2.0);
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_MULTIPLY);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens,token);
    list_append(parser->tokens,operator_token);
    list_append(parser->tokens,token2);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    /*
     * the returned tree should look like this
     *          Root(*)
     *          /    \
     *    Left(2)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->left->data.num_value, 2.0);

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicExpressionTests, BasicSubtraction) {
    // create tokens
    auto token = token_init_float_literal(1, 5.0);
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_MINUS);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens,token);
    list_append(parser->tokens,operator_token);
    list_append(parser->tokens,token2);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    /* the returned tree should look like this
     *          Root(-)
     *          /    \
     *    Left(5)     Right(3)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MINUS);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->left->data.num_value, 5.0);

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}

TEST_F(BasicExpressionTests, BasicDivision) {
    // create tokens
    auto token = token_init_float_literal(1, 15.0);
    auto token2 = token_init_float_literal(1, 3.0);
    auto operator_token = token_init_operator(1, OT_DIVIDE);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens,token);
    list_append(parser->tokens,operator_token);
    list_append(parser->tokens,token2);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    /* the returned tree should look like this
     *          Root(/)
     *          /    \
     *    Left(15)    Right(3)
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
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 3.0);
}