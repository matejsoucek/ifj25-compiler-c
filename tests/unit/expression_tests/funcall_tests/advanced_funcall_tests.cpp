//
// Created by filipv on 18.11.25.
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

class AdvancedFuncallTests : public ExpressionParsingTestBase { };

TEST_F(AdvancedFuncallTests, NestedFuncall) {
    // Test expression: outer(inner())

    auto id_outer = token_init_id(1, "outer");
    auto lparen1 = token_init_symbol(1, ST_LPAREN);
    auto id_inner = token_init_id(1, "inner");
    auto lparen2 = token_init_symbol(1, ST_LPAREN);
    auto rparen2 = token_init_symbol(1, ST_RPAREN); // inner closing
    auto rparen1 = token_init_symbol(1, ST_RPAREN); // outer closing
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, id_outer);
    list_append(parser->tokens, lparen1);
    list_append(parser->tokens, id_inner);
    list_append(parser->tokens, lparen2);
    list_append(parser->tokens, rparen2);
    list_append(parser->tokens, rparen1);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    // verify structure: FUNCALL(outer) -> arg[0]: FUNCALL(inner)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, FUNCALL);

    auto outer_fn = tree->data.function_ptr;
    ASSERT_STREQ(outer_fn->function_name, "outer");
    ASSERT_EQ(outer_fn->arguments->count, 1);

    auto arg_node = (ExpressionTreePtr)list_get_first(outer_fn->arguments);
    ASSERT_NE(arg_node, nullptr);
    ASSERT_EQ(arg_node->type, FUNCALL);

    auto inner_fn = arg_node->data.function_ptr;
    ASSERT_STREQ(inner_fn->function_name, "inner");
    ASSERT_EQ(inner_fn->arguments->count, 0);
}

TEST_F(AdvancedFuncallTests, FuncallWithExpressionArg) {
    // test expression: foo(a + 10)

    auto id_foo = token_init_id(1, "foo");
    auto lparen = token_init_symbol(1, ST_LPAREN);
    auto id_a = token_init_id(1, "a");
    auto op_plus = token_init_operator(1, OT_PLUS);
    auto num_10 = token_init_int_literal(1, 10);
    auto rparen = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, id_foo);
    list_append(parser->tokens, lparen);
    list_append(parser->tokens, id_a);
    list_append(parser->tokens, op_plus);
    list_append(parser->tokens, num_10);
    list_append(parser->tokens, rparen);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    // verify structure: FUNCALL(foo) -> arg[0]: OPERATOR(+)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, FUNCALL);

    auto fn = tree->data.function_ptr;
    ASSERT_STREQ(fn->function_name, "foo");
    ASSERT_EQ(fn->arguments->count, 1);

    auto arg_expr = (ExpressionTreePtr)list_get_first(fn->arguments);
    ASSERT_NE(arg_expr, nullptr);
    ASSERT_EQ(arg_expr->type, OPERATOR);
    ASSERT_EQ(arg_expr->data.operator_type, OT_PLUS);

    // check children of +
    ASSERT_NE(arg_expr->left, nullptr);
    ASSERT_EQ(arg_expr->left->type, VARIABLE);
    ASSERT_STREQ(arg_expr->left->data.var_name, "a");

    ASSERT_NE(arg_expr->right, nullptr);
    ASSERT_EQ(arg_expr->right->type, NUMBER_INT);
    ASSERT_EQ(arg_expr->right->data.num_value, 10.0);
}

TEST_F(AdvancedFuncallTests, BuiltinNested) {
    // Test expression: Ifj.write(Ifj.read_str())

    // Ifj.write
    auto kw1 = token_init_keyword(1, KT_IFJ);
    auto dot1 = token_init_symbol(1, ST_DOT);
    auto id_write = token_init_id(1, "write");
    auto lparen1 = token_init_symbol(1, ST_LPAREN);

    // Ifj.read_str
    auto kw2 = token_init_keyword(1, KT_IFJ);
    auto dot2 = token_init_symbol(1, ST_DOT);
    auto id_read = token_init_id(1, "read_str");
    auto lparen2 = token_init_symbol(1, ST_LPAREN);
    auto rparen2 = token_init_symbol(1, ST_RPAREN);

    auto rparen1 = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, kw1);
    list_append(parser->tokens, dot1);
    list_append(parser->tokens, id_write);
    list_append(parser->tokens, lparen1);
    list_append(parser->tokens, kw2);
    list_append(parser->tokens, dot2);
    list_append(parser->tokens, id_read);
    list_append(parser->tokens, lparen2);
    list_append(parser->tokens, rparen2);
    list_append(parser->tokens, rparen1);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    // Verify structure: BUILDIN_FUNCALL(write) -> arg[0]: BUILDIN_FUNCALL(read_str)
    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, BUILDIN_FUNCALL);

    auto write_fn = tree->data.function_ptr;
    ASSERT_STREQ(write_fn->function_name, "write");
    ASSERT_EQ(write_fn->arguments->count, 1);

    auto arg_node = (ExpressionTreePtr)list_get_first(write_fn->arguments);
    ASSERT_NE(arg_node, nullptr);
    ASSERT_EQ(arg_node->type, BUILDIN_FUNCALL);

    auto read_fn = arg_node->data.function_ptr;
    ASSERT_STREQ(read_fn->function_name, "read_str");
    ASSERT_EQ(read_fn->arguments->count, 0);
}

TEST_F(AdvancedFuncallTests, ComplexMixedArgs) {
    // Test expression: mix(1, nested(), a * b)

    auto id_mix = token_init_id(1, "mix");
    auto lparen_main = token_init_symbol(1, ST_LPAREN);

    // Arg 1: 1
    auto num_1 = token_init_int_literal(1, 1);
    auto comma1 = token_init_symbol(1, ST_COMMA);

    // Arg 2: nested()
    auto id_nested = token_init_id(1, "nested");
    auto lparen_nested = token_init_symbol(1, ST_LPAREN);
    auto rparen_nested = token_init_symbol(1, ST_RPAREN);
    auto comma2 = token_init_symbol(1, ST_COMMA);

    // Arg 3: a * b
    auto id_a = token_init_id(1, "a");
    auto op_mul = token_init_operator(1, OT_MULTIPLY);
    auto id_b = token_init_id(1, "b");

    auto rparen_main = token_init_symbol(1, ST_RPAREN);
    auto eol = (TokenPtr)malloc(sizeof(Token));
    eol->type = TT_EOL;

    list_append(parser->tokens, id_mix);
    list_append(parser->tokens, lparen_main);
    list_append(parser->tokens, num_1);
    list_append(parser->tokens, comma1);
    list_append(parser->tokens, id_nested);
    list_append(parser->tokens, lparen_nested);
    list_append(parser->tokens, rparen_nested);
    list_append(parser->tokens, comma2);
    list_append(parser->tokens, id_a);
    list_append(parser->tokens, op_mul);
    list_append(parser->tokens, id_b);
    list_append(parser->tokens, rparen_main);
    list_append(parser->tokens, eol);
    list_first(parser->tokens);

    ExpressionTreePtr tree = nullptr;
    auto code = parse_expression(parser, &tree);

    ASSERT_EQ(code, OPERATION_OK);

    ASSERT_NE(tree, nullptr);
    ASSERT_EQ(tree->type, FUNCALL);
    auto fn = tree->data.function_ptr;
    ASSERT_STREQ(fn->function_name, "mix");
    ASSERT_EQ(fn->arguments->count, 3);

    // Check args
    list_first(fn->arguments);

    // Arg 1
    auto arg1 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg1->type, NUMBER_INT);
    ASSERT_EQ(arg1->data.num_value, 1.0);

    // Arg 2
    list_next(fn->arguments);
    auto arg2 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg2->type, FUNCALL);
    ASSERT_STREQ(arg2->data.function_ptr->function_name, "nested");

    // Arg 3
    list_next(fn->arguments);
    auto arg3 = (ExpressionTreePtr)list_get_data(fn->arguments);
    ASSERT_EQ(arg3->type, OPERATOR);
    ASSERT_EQ(arg3->data.operator_type, OT_MULTIPLY);
    ASSERT_STREQ(arg3->left->data.var_name, "a");
    ASSERT_STREQ(arg3->right->data.var_name, "b");
}