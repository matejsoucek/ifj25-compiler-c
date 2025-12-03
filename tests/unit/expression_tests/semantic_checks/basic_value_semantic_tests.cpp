//
// Created by filipv on 17.11.25.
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

};

TEST_F(BasicValueSemanticTests, BasicAdd) {
    tree->data.operator_type = OT_PLUS;
    tree->left = prepare_int_subtree(5);
    tree->right = prepare_int_subtree(3);

    bool output = check_tree_semantics(tree);

    ASSERT_EQ(output, 0);
    ASSERT_TRUE(tree->is_constant);
}

TEST_F(BasicValueSemanticTests, BasicAddError) {
    tree->data.operator_type = OT_PLUS;

    tree->left = prepare_int_subtree(5);
    tree->right = prepare_string_subtree("test");

    bool output = check_tree_semantics(tree);
    ASSERT_NE(output, 0);
    ASSERT_TRUE(tree->is_constant);
}

TEST_F(BasicValueSemanticTests, BasicConcatanateStringTest) {
    tree->data.operator_type = OT_PLUS;

    tree->left = prepare_string_subtree("Hello");
    tree->right = prepare_string_subtree("World");

    bool output = check_tree_semantics(tree);
    ASSERT_EQ(output, 0);
    ASSERT_TRUE(tree->is_constant);
}

TEST_F(BasicValueSemanticTests, BasicDivideByZero) {
    tree->data.operator_type = OT_DIVIDE;
    tree->left = prepare_int_subtree(5);
    tree->right = prepare_int_subtree(0);
    bool output = check_tree_semantics(tree);
    ASSERT_NE(output, 0);
}

TEST_F(BasicValueSemanticTests, BasicDivideByString) {
    tree->data.operator_type = OT_DIVIDE;
    tree->left = prepare_int_subtree(5);
    tree->right = prepare_string_subtree("test");
    bool output = check_tree_semantics(tree);
    ASSERT_NE(output, 0);
}