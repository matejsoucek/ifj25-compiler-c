//
// Created by filipv on 27.10.25.
//

#ifndef IFJ25_COMPILER_OPERATION_TREE_H
#define IFJ25_COMPILER_OPERATION_TREE_H

#include "list.h"
#include "token.h"

/* --- Expressions --- */

typedef enum {
    VARIABLE,
    TYPE,       // data is a char* with either "String" | "Num" | "Bool" | "Null"
    OPERATOR,   // data is OperatorType defined in token.h
    FUNCALL,
    NUMBER,
    STRING,
    BOOLEAN,
    NULL_VALUE,
} ExpressionType;

typedef struct {
    char* function_name;
    ListPtr arguments; // doubly linked list of expression trees
} FunctionCall, FunctionCallPtr;

typedef struct {
    ExpressionType type;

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
} ExpressionTree, *ExpressionTreePtr;

/* --- Code statements --- */

typedef enum {
    ST_VAR_DECL,
    ST_ASSIGN,
    ST_LOOP_WHILE,
    ST_COND_IF,
    ST_RETURN,

    // OPTIONAL
    ST_VAR_DECL_ASSIGN, // EXTSTAT
    ST_LOOP_FOR         // CYCLES
} StatementType;

// declaration, assignment and declaration+assignment are the same
typedef struct {
    char* var_name;
    ExpressionTreePtr value; // null if declared only
} AssignStatement, *AssignStatementPtr;

typedef struct {
    ExpressionTreePtr condition;
    ListPtr statements;
    ListPtr else_statements; // null if there is no else branch
} IfStatement, *IfStatementPtr;

typedef struct {
    ExpressionTreePtr condition;
    ListPtr statements;
} WhileStatement, *WhileStatementPt;

typedef struct {
    ExpressionTreePtr value;
} ReturnStatement, *ReturnStatementPtr;

typedef struct statement_tree{
    StatementType type;
    void* data; // pointer to one of the previous statements
} Statement, *StatementPtr;

#endif //IFJ25_COMPILER_OPERATION_TREE_H
