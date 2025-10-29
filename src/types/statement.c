//
// Created by filipv on 29.10.25.
//
#include "statement.h"

#include <stdlib.h>

#include "expression-tree.h"
#include "list.h"

StatementPtr statement_init(StatementType type) {
    // aloc memory for statement
    const auto statement = (StatementPtr) malloc(sizeof(Statement));
    if (statement == nullptr) return nullptr;

    statement->type = type;
    statement->data = nullptr;
    return statement;
}

int statement_assign_set_name(StatementPtr statement, char* var_name);
int statement_assign_set_value(StatementPtr statement, ExpressionTreePtr value);

int statement_if_set_condition(StatementPtr statement, ExpressionTreePtr condition);
int statement_if_set_statements(StatementPtr statement, ListPtr statements);
int statement_if_set_else_statements(StatementPtr statement, ListPtr else_statements);

int statement_while_set_condition(StatementPtr statement, ExpressionTreePtr condition);
int statement_while_set_statements(StatementPtr statement, ListPtr statements);

int statement_return_set_value(StatementPtr statement, ExpressionTreePtr value);

void statement_destroy(StatementPtr statement) {
    if (statement == nullptr) return;

    switch (statement->type) {
        case ST_VAR_DECL:
            // free variable name
            const auto declare_statement = (AssignStatementPtr) statement->data;
            free(declare_statement->var_name);
            break;
        case ST_VAR_DECL_ASSIGN:
        case ST_ASSIGN:
            const auto assign_statement = (AssignStatementPtr) statement->data;
            free(assign_statement->var_name);
            expression_tree_destroy(assign_statement->value);
            break;
        case ST_LOOP_WHILE:
            const auto while_statement = (WhileStatementPt) statement->data;
            expression_tree_destroy(while_statement->condition);
            list_free(while_statement->statements);
            break;
        case ST_COND_IF:
            const auto cond_statement = (IfStatementPtr) statement->data;
            expression_tree_destroy(cond_statement->condition);
            list_free(cond_statement->statements);
            if (cond_statement->else_statements != nullptr) {
                list_free(cond_statement->else_statements);
            }
            break;
        case ST_RETURN:
            const auto return_statement = (ReturnStatementPtr) statement->data;
            expression_tree_destroy(return_statement->value);
            break;

        case ST_LOOP_FOR:
            // not implemented yet
            break;
    }

    free(statement);
}