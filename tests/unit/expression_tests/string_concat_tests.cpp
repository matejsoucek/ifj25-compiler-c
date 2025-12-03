//
// Created by filipv on 25.11.25.
//

#include "expression_parsing_test_base.h"

extern "C" {
    #include "../../../src/list.h"
#include "../../../src/parser-token.h"
#include "../../../src/parser.h"
#include "../../../src/precedence_analysis.h"
#include "error_codes.h"
}


class StringConcatTest : public ExpressionParsingTestBase { };

TEST_F(StringConcatTest, BasicConcatTest) {
    // create tokens
    auto token = token_init_id(1, "a");
    auto token2 = token_init_id(1, "b");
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
     *    Left(a)     Right(b)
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
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "b");
}

TEST_F(StringConcatTest, BasicConcatTest2) {
    // create tokens
    auto token = token_init_string(1, "a");
    auto token2 = token_init_string(1, "b");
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
     *    Left(a)     Right(b)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, STRING);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, STRING);
    ASSERT_STREQ(tree->right->data.var_name, "b");
}