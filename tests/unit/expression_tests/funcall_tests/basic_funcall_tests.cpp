#include <gtest/gtest.h>
#include "../expression_parsing_test_base.h"
#include "../../../../src/precedence_analysis.h"

extern "C" {
    #include "../../../../src/parser.h"
#include "../../../../src/precedence_analysis.h"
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

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, FUNCALL);
    ASSERT_STREQ(tree->data.function_ptr->function_name, "funkce");
    ASSERT_EQ(tree->data.function_ptr->arguments->count, 1);
    auto arg = (ExpressionTreePtr)tree->data.function_ptr->arguments->first->data;
    ASSERT_EQ(arg->is_constant, false);
    ASSERT_EQ(arg->type, VARIABLE);
    ASSERT_STREQ(arg->data.var_name, "var");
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

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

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

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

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

TEST_F(BasicFuncallTests, BuildInNoParam) {
    // Ifj.read_str() EOL
    auto kw = token_init_keyword(1, KT_IFJ);
    auto dot = token_init_symbol(1, ST_DOT);
    auto func_id = token_init_id(1, "read_str");
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto rparen = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, kw);
    list_append(parser->tokens, dot);
    list_append(parser->tokens, func_id);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, BUILDIN_FUNCALL);
    auto fn = tree->data.function_ptr;
    ASSERT_NE(fn, nullptr);
    ASSERT_STREQ(fn->function_name, "read_str");
    ASSERT_EQ(fn->arguments->count, 0);

    // check next token
    auto active_token = (TokenPtr)parser->tokens->active->data;
    ASSERT_EQ(active_token->type, TT_EOL);
}

TEST_F(BasicFuncallTests, UserFuncallMultiParam) {
    // user_func(1.5, param2, "hello") EOL
    auto func_id = token_init_id(1, "user_func");
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto arg1 = token_init_float_literal(1, 1.5);
    auto comma1 = token_init_symbol(1, ST_COMMA);
    auto arg2 = token_init_id(1, "param2");
    auto comma2 = token_init_symbol(1, ST_COMMA);
    auto arg3 = token_init_string(1, "\"hello\""); // Note: Tokenizer might store as "hello"
    auto rparen = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, func_id);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, arg1);
    list_append(parser->tokens, comma1);
    list_append(parser->tokens, arg2);
    list_append(parser->tokens, comma2);
    list_append(parser->tokens, arg3);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, FUNCALL);
    auto fn = tree->data.function_ptr;
    ASSERT_NE(fn, nullptr);
    ASSERT_STREQ(fn->function_name, "user_func");
    ASSERT_EQ(fn->arguments->count, 3);

    // Arg 1: 1.5
    list_first(fn->arguments);
    auto arg_node1 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg_node1->type, NUMBER_FLOAT);
    ASSERT_EQ(arg_node1->data.num_value, 1.5);

    // Arg 2: param2
    list_next(fn->arguments);
    auto arg_node2 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg_node2->type, VARIABLE);
    ASSERT_STREQ(arg_node2->data.var_name, "param2");

    // Arg 3: "hello"
    list_next(fn->arguments);
    auto arg_node3 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg_node3->type, STRING);
    ASSERT_NE(arg_node3->data.str_value, nullptr);

    // check next token
    auto active_token = (TokenPtr)parser->tokens->active->data;
    ASSERT_EQ(active_token->type, TT_EOL);
}

TEST_F(BasicFuncallTests, UnknownBuiltIn) {
    // Ifj.bad_func() EOL -> Should return NULL (Error 3)
    auto kw = token_init_keyword(1, KT_IFJ);
    auto dot = token_init_symbol(1, ST_DOT);
    auto func_id = token_init_id(1, "bad_func"); // Not in the builtins list
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto rparen = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, kw);
    list_append(parser->tokens, dot);
    list_append(parser->tokens, func_id);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    // parse_expression should return NULL (due to error 3 being propagated)
    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_NE(code, OPERATION_OK);

    ASSERT_EQ(tree, nullptr);
}