//
// Created by filipv on 25.11.25.
//

#include <gtest/gtest.h>
#include "../expression_parsing_test_base.h"

extern "C" {
    #include "../../../../src/parser.h"
#include "../../../../src/precedence_analysis.h"
#include "../../../../src/token.h"
#include "../../../../src/list.h"
#include "error_codes.h"
}

class BuildInFuncallTests : public ExpressionParsingTestBase { };

TEST_F(BuildInFuncallTests, IfjFloor) {
    auto kw = token_init_keyword(1, KT_IFJ);
    auto dot = token_init_symbol(1, ST_DOT);
    auto token = token_init_id(1, "floor");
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

    ASSERT_STREQ(fn->function_name, "floor");
    ASSERT_EQ(fn->arguments->count, 1);
    auto arg = (ExpressionTreePtr)fn->arguments->first->data;
    ASSERT_EQ(arg->is_constant, false);
    ASSERT_EQ(arg->type, VARIABLE);
    ASSERT_STREQ(arg->data.var_name, "var");

    // check next token
    auto active_token = (TokenPtr)parser->tokens->active->data;
    ASSERT_EQ(active_token->type, TT_EOL);
}