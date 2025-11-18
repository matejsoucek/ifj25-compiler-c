#include <gtest/gtest.h>
#include "../expression_parsing_test_base.h"
#include "parser/precedence_analysis.h"

extern "C" {
    #include "parser/parser.h"
    #include "parser/precedence_analysis.h"
}

class BasicFuncallTests : public ExpressionParsingTestBase { };

TEST_F(BasicFuncallTests, test1) {
    auto token = token_init_id(1, "funkce");
    auto token2 = token_init_symbol(1 , ST_LPAREN);
    auto token3 = token_init_id(1, "var");
    auto token4 = token_init_symbol(1, ST_RPAREN);

    auto token5 = (TokenPtr)malloc(sizeof(Token));
    token5->type = TT_EOL;

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, token3);
    list_append(parser->tokens, token4);
    list_append(parser->tokens, token5);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    ASSERT_NE(tree, nullptr);
}

TEST_F(BasicFuncallTests, FuncallNoParam) {
    auto token = token_init_id(1, "funkce");
    auto token2 = token_init_symbol(1 , ST_LPAREN);
    auto token4 = token_init_symbol(1, ST_RPAREN);
    auto token5 = (TokenPtr)malloc(sizeof(Token));
    token5->type = TT_EOL;

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, token);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, token4);
    list_append(parser->tokens, token5);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    ASSERT_NE(tree, nullptr);
    auto active_token = (TokenPtr)parser->tokens->active->data;
    ASSERT_EQ(active_token->type, TT_EOL);
}


TEST_F(BasicFuncallTests, BuildInFunCallTest) {
    auto kw = token_init_keyword(1, KT_IFJ);
    auto dot = token_init_symbol(1, ST_DOT);
    auto token = token_init_id(1, "write");
    auto token2 = token_init_symbol(1 , ST_LPAREN);
    auto token3 = token_init_id(1, "var");
    auto token4 = token_init_symbol(1, ST_RPAREN);
    auto token5 = (TokenPtr)malloc(sizeof(Token));
    token5->type = TT_EOL;

    // put tokens to the list and set activity to the first element
    list_append(parser->tokens, kw);
    list_append(parser->tokens, dot);
    list_append(parser->tokens, token);
    list_append(parser->tokens, token2);
    list_append(parser->tokens, token3);
    list_append(parser->tokens, token4);
    list_append(parser->tokens, token5);
    list_first(parser->tokens);

    auto tree = parse_expression(parser);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, BUILDIN_FUNCALL);
    auto fn = tree->data.function_ptr;
    ASSERT_NE(fn, nullptr);

    ASSERT_STREQ(fn->function_name, "write");
    ASSERT_EQ(fn->arguments->count, 1);
    auto arg = (ExpressionTreePtr)fn->arguments->first->data;
    ASSERT_EQ(arg->is_constant, false);
    ASSERT_EQ(arg->type, VARIABLE);
    ASSERT_STREQ(arg->data.var_name, "var");

    // check next token
    auto active_token = (TokenPtr)parser->tokens->active->data;
    ASSERT_EQ(active_token->type, TT_EOL);
}