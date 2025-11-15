//
// Created by filipv on 29.10.25.
//
#include "expression-tree.h"

#include <stdlib.h>

ExpressionTreePtr expression_tree_init(const ExpressionType type) {
    auto const tree = (ExpressionTreePtr)malloc(sizeof(ExpressionTree));
    tree->type = type;
    tree->expected_outcome = type;

    tree->left = nullptr;
    tree->right = nullptr;
    return tree;
}

bool expression_tree_is_leaf_node(ExpressionTreePtr tree) {
    return tree->left == nullptr && tree->right == nullptr;
}

void expression_tree_add_left(ExpressionTreePtr tree, ExpressionTreePtr left) {
    tree->left = left;
    left->parent = tree;
}

void expression_tree_add_right(ExpressionTreePtr tree, ExpressionTreePtr right) {
    tree->right = right;
    right->parent = tree;
}

void expression_tree_destroy(ExpressionTreePtr tree) {
    if (tree == nullptr) return;

    expression_tree_destroy((ExpressionTreePtr)tree->left);
    expression_tree_destroy((ExpressionTreePtr)tree->right);

    free(tree);
}