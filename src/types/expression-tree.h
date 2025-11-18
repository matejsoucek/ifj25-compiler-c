//
// Created by filipv on 27.10.25.
//

#ifndef IFJ25_COMPILER_OPERATION_TREE_H
#define IFJ25_COMPILER_OPERATION_TREE_H

#include "list.h"
#include "token.h"

/* --- Struct definitions --- */

typedef enum {
    VARIABLE,
    TYPE,       // data is a char* with either "String" | "Num" | "Bool" | "Null"
    OPERATOR,   // data is OperatorType defined in token.h
    FUNCALL,
    BUILDIN_FUNCALL,
    NUMBER_INT,
    NUMBER_FLOAT,
    STRING,
    BOOLEAN,
    NULL_VALUE,
    UNKNOWN_TYPE
} ExpressionType;

typedef struct {
    char* function_name;
    ListPtr arguments; // doubly linked list of expression trees
} FunctionCall, *FunctionCallPtr;

typedef struct expression_tree{
    ExpressionType type;
    ListPtr expected_outcome; // list of ints representing ExpressionType (only for optimization and parsing purposes)
    bool is_constant;

    union {
        char* var_name;
        char* type_name;

        FunctionCallPtr function_ptr;
        OperatorType operator_type;

        bool bool_value;
        double num_value;
        char* str_value;
    } data;

    struct expression_tree* left;
    struct expression_tree* right;
    struct expression_tree* parent;
} ExpressionTree, *ExpressionTreePtr;

/* --- Function prototypes --- */

ExpressionTreePtr expression_tree_init(ExpressionType type);

bool expression_tree_is_leaf_node(ExpressionTreePtr tree);

void expression_tree_add_left(ExpressionTreePtr tree, ExpressionTreePtr left);

void expression_tree_add_right(ExpressionTreePtr tree, ExpressionTreePtr right);

void expression_tree_destroy(ExpressionTreePtr tree);

int expression_tree_add_expected_outcome(ExpressionTreePtr tree, ExpressionType type);

int expression_tree_remove_expected_outcome(ExpressionTreePtr tree, ExpressionType type);

bool expression_tree_contains_expected_outcome(ExpressionTreePtr tree, ExpressionType type);

int expression_tree_set_expected_outcome(ExpressionTreePtr tree, ExpressionType type);

bool expression_tree_is_expected_outcome(ExpressionTreePtr tree, ExpressionType type);

#endif //IFJ25_COMPILER_OPERATION_TREE_H
