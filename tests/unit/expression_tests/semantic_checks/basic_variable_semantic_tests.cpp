//
// Created by filipv on 18.11.25.
//
#include <gtest/gtest.h>

extern "C" {
#include "../../../../src/precedence_analysis.h"
}

class BasicValueSemanticTests : public ::testing::Test {
protected:
    ExpressionTreePtr tree = nullptr;

    void SetUp() override {
        tree = expression_tree_init(OPERATOR);
    }

    void TearDown() override {
        expression_tree_destroy(tree);
    }

    static ExpressionTreePtr prepare_int_subtree(int a) {
        const auto subtree = expression_tree_init(NUMBER_INT);
        subtree->data.num_value = a;
        return subtree;
    }

    static ExpressionTreePtr prepare_string_subtree(const char* str) {
        const auto subtree = expression_tree_init(STRING);
        subtree->data.str_value = strdup(str);
        return subtree;
    }

    static ExpressionTreePtr prepare_variable_subtree(const char* var_name) {
        const auto subtree = expression_tree_init(VARIABLE);
        subtree->data.var_name = strdup(var_name);
        return subtree;
    }

};
