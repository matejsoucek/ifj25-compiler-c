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
