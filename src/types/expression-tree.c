//
// Created by filipv on 29.10.25.
//
#include "expression-tree.h"

#include <stdlib.h>

ExpressionTreePtr expression_tree_init(const ExpressionType type) {
    const auto tree = (ExpressionTreePtr)malloc(sizeof(ExpressionTree));
    tree->type = type;

    tree->left = nullptr;
    tree->right = nullptr;
    return tree;
}

void expression_tree_destroy(ExpressionTreePtr tree) {
    if (tree == nullptr) return;

    expression_tree_destroy((ExpressionTreePtr)tree->left);
    expression_tree_destroy((ExpressionTreePtr)tree->right);

    free(tree);
}