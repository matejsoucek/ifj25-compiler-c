//
// Created by filipv on 29.10.25.
//
#include "expression-tree.h"

#include <stdlib.h>

#include "ast.h"

bool expression_tree_contains_expected_outcome(ExpressionTreePtr tree, ExpressionType type) {
    list_first(tree->expected_outcome);

    while (list_is_active(tree->expected_outcome)) {
        int active_value = tree->expected_outcome->active->value;
        if (((ExpressionType) active_value) == type) return true;
        list_next(tree->expected_outcome);
    }
    return false;
}

int expression_tree_add_expected_outcome(ExpressionTreePtr tree, ExpressionType type) {
    list_first(tree->expected_outcome);

    if (expression_tree_contains_expected_outcome(tree, type))
        return 0;

    return list_append_int(tree->expected_outcome, type);
}

bool expression_tree_is_expected_outcome(ExpressionTreePtr tree, ExpressionType type) {
    return expression_tree_contains_expected_outcome(tree, type) && tree->expected_outcome->count == 1;
}

int expression_tree_remove_expected_outcome(ExpressionTreePtr tree, ExpressionType type) {
    if (expression_tree_contains_expected_outcome(tree, type)) {
        list_delete_active(tree->expected_outcome);
    }
    return 0;
}

int expression_tree_set_expected_outcome(ExpressionTreePtr tree, ExpressionType type) {
    list_free(tree->expected_outcome);
    list_init(&tree->expected_outcome, DLL_TYPE_INT);
    return expression_tree_add_expected_outcome(tree, type);
}

ExpressionTreePtr expression_tree_init(const ExpressionType type) {
    auto const tree = (ExpressionTreePtr) malloc(sizeof(ExpressionTree));
    if (tree == nullptr) return nullptr;

    tree->type = type;
    list_init(&tree->expected_outcome, DLL_TYPE_INT);

    if (!(type == FUNCALL || type == BUILDIN_FUNCALL))
        expression_tree_add_expected_outcome(tree, type);

    tree->is_constant = false;
    if (!(type == VARIABLE || type == FUNCALL))
        tree->is_constant = true;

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

    expression_tree_destroy((ExpressionTreePtr) tree->left);
    expression_tree_destroy((ExpressionTreePtr) tree->right);


    if (tree->type == FUNCALL || tree->type == BUILDIN_FUNCALL) {
        if (tree->data.function_ptr != nullptr) {
            if (tree->data.function_ptr->arguments != nullptr) {
                list_free(tree->data.function_ptr->arguments);
                tree->data.function_ptr->arguments = nullptr;
            }
            if (tree->data.function_ptr->function_name != nullptr) {
                free(tree->data.function_ptr->function_name);
                tree->data.function_ptr->function_name = nullptr;
            }
            free(tree->data.function_ptr);
            tree->data.function_ptr = nullptr;
        }
    }

    list_free(tree->expected_outcome);

    free(tree);
    tree = nullptr;
}
