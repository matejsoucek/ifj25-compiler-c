#include <gtest/gtest.h>

extern "C" {
    #include "../../../../src/list.h"
#include "../../../../src/expression-tree.h"
}

class BasicListIntTest : public ::testing::Test {
protected:
    ExpressionTreePtr tree = nullptr;

    void SetUp() override {
        tree = expression_tree_init(BOOLEAN);
    }

    void TearDown() override {
        expression_tree_destroy(tree);
    }
};

TEST_F(BasicListIntTest, AddingElements) {
    ASSERT_EQ(tree->expected_outcome->count, 1);

    expression_tree_add_expected_outcome(tree, BOOLEAN);
    ASSERT_EQ(tree->expected_outcome->count, 1);

    expression_tree_add_expected_outcome(tree, STRING);
    ASSERT_EQ(tree->expected_outcome->count, 2);

    expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
    ASSERT_EQ(tree->expected_outcome->count, 3);
}

TEST_F(BasicListIntTest, CheckingElements) {
    auto found_bool = expression_tree_contains_expected_outcome(tree, BOOLEAN);
    ASSERT_TRUE(found_bool);

    found_bool = false;
    expression_tree_add_expected_outcome(tree, BOOLEAN);
    found_bool = expression_tree_contains_expected_outcome(tree, BOOLEAN);
    ASSERT_TRUE(found_bool);

    found_bool = false;
    ASSERT_EQ(found_bool, false);
    expression_tree_add_expected_outcome(tree, STRING);
    found_bool = expression_tree_contains_expected_outcome(tree, STRING);
    ASSERT_EQ(found_bool, true);


    found_bool = false;
    ASSERT_EQ(found_bool, false);
    expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_FLOAT);
    ASSERT_EQ(found_bool, true);

    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_INT);
    ASSERT_EQ(found_bool, false);
    expression_tree_add_expected_outcome(tree, NUMBER_INT);
    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_INT);
    ASSERT_EQ(found_bool, true);
}

TEST_F(BasicListIntTest, RemovingElements) {
    auto found_bool = expression_tree_contains_expected_outcome(tree, BOOLEAN);
    ASSERT_TRUE(found_bool);

    expression_tree_remove_expected_outcome(tree, BOOLEAN);
    found_bool = expression_tree_contains_expected_outcome(tree, BOOLEAN);
    ASSERT_FALSE(found_bool);

    expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
    expression_tree_add_expected_outcome(tree, STRING);
    expression_tree_add_expected_outcome(tree, NUMBER_INT);

    ASSERT_EQ(tree->expected_outcome->count, 3);

    expression_tree_remove_expected_outcome(tree, NUMBER_FLOAT);
    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_FLOAT);
    ASSERT_FALSE(found_bool);
    ASSERT_EQ(tree->expected_outcome->count, 2);

    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_INT);
    ASSERT_TRUE(found_bool);

    expression_tree_remove_expected_outcome(tree, NUMBER_INT);
    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_INT);
    ASSERT_FALSE(found_bool);

    expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
    ASSERT_EQ(tree->expected_outcome->count, 2);
    found_bool = expression_tree_contains_expected_outcome(tree, NUMBER_FLOAT);
    ASSERT_TRUE(found_bool);
}


