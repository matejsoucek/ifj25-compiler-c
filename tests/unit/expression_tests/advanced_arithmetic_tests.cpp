//
// Created by filipv on 10.11.25.
//

#include "expression_parsing_test_base.h"

extern "C" {
    #include "../../../src/parser.h"
#include "../../../src/precedence_analysis.h"
#include "error_codes.h"
}

class AdvancedArithmeticTests : public ExpressionParsingTestBase { };

TEST_F(AdvancedArithmeticTests, PlusThenMultiply) {
    // create tokens
    auto token1 = token_init_id(1, "a");
    auto token2 = token_init_id(1, "b");
    auto token3 = token_init_id(1, "c");
    auto operator_token1 = token_init_operator(1, OT_PLUS);
    auto operator_token2 = token_init_operator(1, OT_MULTIPLY);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token1);
    list_append(parser->tokens,operator_token1);
    list_append(parser->tokens,token2);
    list_append(parser->tokens,operator_token2);
    list_append(parser->tokens,token3);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *          Root(+)
     *          /    \
     *    Left(a)     Right(*)
     *                /    \
     *           Left(b)    Right(c)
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
    tree = tree->right;
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "b");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "c");
}

TEST_F(AdvancedArithmeticTests, MultiplyThenPlus) {
    // create tokens
    auto token1 = token_init_id(1, "a");
    auto token2 = token_init_id(1, "b");
    auto token3 = token_init_id(1, "c");
    auto operator_token1 = token_init_operator(1, OT_PLUS);
    auto operator_token2 = token_init_operator(1, OT_MULTIPLY);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token1);
    list_append(parser->tokens, operator_token2);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, operator_token1);
    list_append(parser->tokens, token3);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *               Root(+)
     *               /    \
     *           Left(*)  Right(c)
     *           /    \
     *      Left(a)    Right(b)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "c");

    // left node
    tree = tree->left;
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // left node
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // right node
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "b");
}

TEST_F(AdvancedArithmeticTests, DivisionWithBrackets) {
    // test expression: 15.0 / (a + 2.0)

    // create tokens
    auto token15 = token_init_float_literal(1, 15.0);
    auto token3 = token_init_id(1, "a");
    auto token2 = token_init_float_literal(1, 2.0);
    auto op_divide = token_init_operator(1, OT_DIVIDE);
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto rparen = token_init_symbol(1, ST_RPAREN);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token15);
    list_append(parser->tokens, op_divide);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, token3);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, rparen);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this (overriding precedence)
     *          Root(/)
     *          /    \
     *    Left(15.0)  Right(+)
     *                  /    \
     *          Left(a)    Right(2.0)
     */

    // root node
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_DIVIDE);

    // left node (15.0)
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->left->data.num_value, 15.0);

    // right node (+)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, OPERATOR);
    ASSERT_EQ(tree->right->data.operator_type, OT_PLUS);

    // left child of '+' (3.0)
    ASSERT_NE(tree->right->left, nullptr);
    ASSERT_EQ(tree->right->left->type, VARIABLE);
    ASSERT_STREQ(tree->right->left->data.var_name, "a");

    // right child of '+' (2.0)
    ASSERT_NE(tree->right->right, nullptr);
    ASSERT_EQ(tree->right->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->right->data.num_value, 2.0);
}

TEST_F(AdvancedArithmeticTests, ComplexExpression) {
    // test expression: (a + 2.0) * (b - 4.0) / 5.0

    // create tokens
    auto token1 = token_init_id(1, "a");
    auto token2 = token_init_float_literal(1, 2.0);
    auto token3 = token_init_id(1, "b");
    auto token4 = token_init_float_literal(1, 4.0);
    auto token5 = token_init_float_literal(1, 5.0);
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto op_minus = token_init_operator(1, OT_MINUS);
    auto op_multiply = token_init_operator(1, OT_MULTIPLY);
    auto op_divide = token_init_operator(1, OT_DIVIDE);
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto rparen = token_init_symbol(1, ST_RPAREN);

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, token1);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, op_multiply);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, token3);
    list_append(parser->tokens, op_minus);
    list_append(parser->tokens, token4);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, op_divide);
    list_append(parser->tokens, token5);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * (a + 2.0) * (b - 4.0) / 5.0
     *
     * the returned tree should look like this
     *                 Root(/)
     *                 /    \
     *           Left(*)      Right(5)
     *           /    \
     *     Left(+)     Right(-)
     *     /    \      /    \
     *    a      2    b      4
     */

    // root node (/)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_DIVIDE);

    // root->right (5.0)
    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_FLOAT);
    ASSERT_EQ(tree->right->data.num_value, 5.0);

    // root->left (*)
    auto multiply_node = tree->left;
    ASSERT_NE(multiply_node, nullptr);
    ASSERT_EQ(multiply_node->type, OPERATOR);
    ASSERT_EQ(multiply_node->data.operator_type, OT_MULTIPLY);

    // * -> left (+)
    auto plus_node = multiply_node->left;
    ASSERT_NE(plus_node, nullptr);
    ASSERT_EQ(plus_node->type, OPERATOR);
    ASSERT_EQ(plus_node->data.operator_type, OT_PLUS);

    // + -> left (a)
    ASSERT_NE(plus_node->left, nullptr);
    ASSERT_EQ(plus_node->left->type, VARIABLE);
    ASSERT_STREQ(plus_node->left->data.var_name, "a");

    // + -> right (2.0)
    ASSERT_NE(plus_node->right, nullptr);
    ASSERT_EQ(plus_node->right->type, NUMBER_FLOAT);
    ASSERT_EQ(plus_node->right->data.num_value, 2.0);

    // * -> right (-)
    auto minus_node = multiply_node->right;
    ASSERT_NE(minus_node, nullptr);
    ASSERT_EQ(minus_node->type, OPERATOR);
    ASSERT_EQ(minus_node->data.operator_type, OT_MINUS);

    // - -> left (b)
    ASSERT_NE(minus_node->left, nullptr);
    ASSERT_EQ(minus_node->left->type, VARIABLE);
    ASSERT_STREQ(minus_node->left->data.var_name, "b");

    // - -> right (4.0)
    ASSERT_NE(minus_node->right, nullptr);
    ASSERT_EQ(minus_node->right->type, NUMBER_FLOAT);
    ASSERT_EQ(minus_node->right->data.num_value, 4.0);
}

TEST_F(AdvancedArithmeticTests, NestedParenthesesWithVariables) {
    // test expression: a * (b - (c / 1))

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto token_b = token_init_id(1, "b");
    auto token_c = token_init_id(1, "c");
    auto token_1 = token_init_int_literal(1, 1);

    auto op_mul = token_init_operator(1, OT_MULTIPLY);
    auto op_sub = token_init_operator(1, OT_MINUS);
    auto op_div = token_init_operator(1, OT_DIVIDE);

    // We need distinct tokens for each parenthesis
    auto lparen1 = token_init_symbol(1, ST_LPAREN);
    auto lparen2 = token_init_symbol(1, ST_LPAREN);
    auto rparen1 = token_init_symbol(1, ST_RPAREN);
    auto rparen2 = token_init_symbol(1, ST_RPAREN);


    // put tokens to the list: a * ( b - ( c / 1 ) )
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_mul);
    list_append(parser->tokens, lparen1);
    list_append(parser->tokens, token_b);
    list_append(parser->tokens, op_sub);
    list_append(parser->tokens, lparen2);
    list_append(parser->tokens, token_c);
    list_append(parser->tokens, op_div);
    list_append(parser->tokens, token_1);
    list_append(parser->tokens, rparen1);
    list_append(parser->tokens, rparen2);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the returned tree should look like this
     *                     Root(*)
     *                     /    \
     *               Left(a)     Right(-)
     *                            /    \
     *                       Left(b)  Right(/)
     *                                  /    \
     *                              Left(c)  Right(1)
     */

    // root node (*)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    // root->left (a)
    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    // root->right (-)
    auto minus_node = tree->right;
    ASSERT_NE(minus_node, nullptr);
    ASSERT_EQ(minus_node->type, OPERATOR);
    ASSERT_EQ(minus_node->data.operator_type, OT_MINUS);

    // - -> left (b)
    ASSERT_NE(minus_node->left, nullptr);
    ASSERT_EQ(minus_node->left->type, VARIABLE);
    ASSERT_STREQ(minus_node->left->data.var_name, "b");

    // - -> right (/)
    auto divide_node = minus_node->right;
    ASSERT_NE(divide_node, nullptr);
    ASSERT_EQ(divide_node->type, OPERATOR);
    ASSERT_EQ(divide_node->data.operator_type, OT_DIVIDE);

    // / -> left (c)
    ASSERT_NE(divide_node->left, nullptr);
    ASSERT_EQ(divide_node->left->type, VARIABLE);
    ASSERT_STREQ(divide_node->left->data.var_name, "c");

    // / -> right (1)
    ASSERT_NE(divide_node->right, nullptr);
    ASSERT_EQ(divide_node->right->type, NUMBER_INT);
    ASSERT_EQ(divide_node->right->data.num_value, 1);
}

TEST_F(AdvancedArithmeticTests, DivisionInBracketsWithVariable) {
    // test expression: (c / 1)
    auto token_c = token_init_id(1, "c");
    auto token_1 = token_init_int_literal(1, 1);

    auto op_div = token_init_operator(1, OT_DIVIDE);

    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto rparen = token_init_symbol(1, ST_RPAREN);

    list_append(parser->tokens, lparen);
    list_append(parser->tokens, token_c);
    list_append(parser->tokens, op_div);
    list_append(parser->tokens, token_1);
    list_append(parser->tokens, rparen);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_DIVIDE);

    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "c");

    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, NUMBER_INT);
    ASSERT_EQ(tree->right->data.num_value, 1);
}