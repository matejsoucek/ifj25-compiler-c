//
// Created by filipv on 10.11.25.
//

#include "reducing_expression_test_base.h"

extern "C" {
    #include "types/list.h"
    #include "types/parser-token.h"
}

void ReducingExpressionTestBase::SetUp() {
    list_init(&stack, DLL_TYPE_PARSER_TOKEN);

    // prepare the stack with a standard bottom and handle
    list_append(stack, parser_token_init_bottom());
    list_append(stack, parser_token_init_handle());
}

void ReducingExpressionTestBase::TearDown() {
    list_free(stack);
}