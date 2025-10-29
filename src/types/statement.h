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

#endif //IFJ25_COMPILER_STATEMENT_H