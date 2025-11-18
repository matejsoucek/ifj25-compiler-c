//
// Created by filipv on 29.10.25.
//

#ifndef IFJ25_COMPILER_STATEMENT_H
#define IFJ25_COMPILER_STATEMENT_H
#include "list.h"
#include "expression-tree.h"

/* --- Struct definitions --- */

typedef enum {
    ST_VAR_DECL,
    ST_ASSIGN,
    ST_LOOP_WHILE,
    ST_COND_IF,
    ST_RETURN,
    ST_BLOCK,

    // OPTIONAL
    ST_VAR_DECL_ASSIGN, // EXTSTAT
    ST_LOOP_FOR // CYCLES
} StatementType;

// declaration, assignment and declaration+assignment are the same
typedef struct {
    char *var_name;
    ExpressionTreePtr value; // null if declared only
} AssignStatement, *AssignStatementPtr;

typedef struct {
    ExpressionTreePtr condition;
    ListPtr statements;
    ListPtr else_statements; // null if there is no else branch
} IfStatement, *IfStatementPtr;

typedef struct {
    ListPtr statements;
    } BlockStatement, *BlockStatementPtr;

typedef struct {
    ExpressionTreePtr condition;
    ListPtr statements;
} WhileStatement, *WhileStatementPtr;

typedef struct {
    ExpressionTreePtr value;
} ReturnStatement, *ReturnStatementPtr;

typedef struct statement_tree {
    StatementType type;
    void *data; // pointer to one of the previous statements
} Statement, *StatementPtr;

/* --- Function prototypes --- */

StatementPtr statement_init(StatementType type);

int statement_assign_set_name(StatementPtr statement, char *var_name);

int statement_assign_set_value(StatementPtr statement, ExpressionTreePtr value);

int statement_if_set_condition(StatementPtr statement, ExpressionTreePtr condition);

int statement_if_set_statements(StatementPtr statement, ListPtr statements);

int statement_if_set_else_statements(StatementPtr statement, ListPtr else_statements);

int statement_while_set_condition(StatementPtr statement, ExpressionTreePtr condition);

int statement_while_set_statements(StatementPtr statement, ListPtr statements);

int statement_return_set_value(StatementPtr statement, ExpressionTreePtr value);

void statement_destroy(StatementPtr statement);


#endif //IFJ25_COMPILER_STATEMENT_H
