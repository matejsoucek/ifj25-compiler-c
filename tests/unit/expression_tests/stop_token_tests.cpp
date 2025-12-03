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

class StopTokenTests : public ExpressionParsingTestBase { };

TEST_F(StopTokenTests, StopsParsingAtClosingParenthesis) {
    // simulates parsing the expression inside: if (a + b) { ... }
    // the parser should parse "a + b" and stop before consuming ")"

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto token_b = token_init_id(1, "b");
    auto rparen = token_init_symbol(1, ST_RPAREN);

    // extra token to show it stops
    auto lbrace = token_init_symbol(1, ST_LBRACE);

    // put tokens to the list: a + b ) {
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, token_b);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, lbrace);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the parser should successfully build the tree for "a + b"
     *           Root(+)
     *           /    \
     *     Left(a)     Right(b)
     */

    // check that the tree is correct
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_PLUS);

    ASSERT_NE(tree->left, nullptr);
    ASSERT_EQ(tree->left->type, VARIABLE);
    ASSERT_STREQ(tree->left->data.var_name, "a");

    ASSERT_NE(tree->right, nullptr);
    ASSERT_EQ(tree->right->type, VARIABLE);
    ASSERT_STREQ(tree->right->data.var_name, "b");

    // check that the parser's active token is now ')'
    ASSERT_TRUE(list_is_active(parser->tokens));
    auto stop_token = (TokenPtr)list_get_data(parser->tokens);
    ASSERT_NE(stop_token, nullptr);
    ASSERT_EQ(stop_token->type, TT_SYMBOL);
    ASSERT_EQ(stop_token->Data.symbol, ST_RPAREN);
}

TEST_F(StopTokenTests, StopsParsingAtDollarEquivalent) {
    // simulates parsing an expression at the end of a statement,
    // example: return a * b
    // the next token might be '}' (ST_RBRACE), which maps to IDX_DOLLAR.
    // the parser should complete "a * b" and stop, leaving '}' for the main parser.

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto op_mul = token_init_operator(1, OT_MULTIPLY);
    auto token_b = token_init_id(1, "b");
    auto rbrace = token_init_symbol(1, ST_RBRACE);

    // put tokens to the list: a * b }
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, op_mul);
    list_append(parser->tokens, token_b);
    list_append(parser->tokens, rbrace);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    /*
     * the parser should successfully build the tree for "a * b"
     *           Root(*)
     *           /    \
     *     Left(a)    Right(b)
     */

    // check that the tree is correct
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, OPERATOR);
    ASSERT_EQ(tree->data.operator_type, OT_MULTIPLY);

    ASSERT_NE(tree->left, nullptr);
    ASSERT_STREQ(tree->left->data.var_name, "a");
    ASSERT_NE(tree->right, nullptr);
    ASSERT_STREQ(tree->right->data.var_name, "b");

    // check that the parser's active token is now '}'
    ASSERT_TRUE(list_is_active(parser->tokens));
    auto stop_token = (TokenPtr)list_get_data(parser->tokens);
    ASSERT_NE(stop_token, nullptr);
    ASSERT_EQ(stop_token->type, TT_SYMBOL);
    ASSERT_EQ(stop_token->Data.symbol, ST_RBRACE);
}

TEST_F(StopTokenTests, StopsParsingAfterSingleTerminal) {
    // simulates parsing the expression: if (a) ...
    // the parser should parse "a" and stop at ")".

    // create tokens
    auto token_a = token_init_id(1, "a");
    auto rparen = token_init_symbol(1, ST_RPAREN);

    // put tokens to the list: a )
    list_append(parser->tokens, token_a);
    list_append(parser->tokens, rparen);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    // check that the tree is correct (just the variable "a")
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, VARIABLE);
    ASSERT_STREQ(tree->data.var_name, "a");

    // check that the parser's active token is now ')'
    ASSERT_TRUE(list_is_active(parser->tokens));
    auto stop_token = (TokenPtr)list_get_data(parser->tokens);
    ASSERT_NE(stop_token, nullptr);
    ASSERT_EQ(stop_token->type, TT_SYMBOL);
    ASSERT_EQ(stop_token->Data.symbol, ST_RPAREN);
}