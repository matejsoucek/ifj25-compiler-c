//
// Created by filipv on 29.10.25.
//
#include "statement.h"

#include <stdlib.h>

#include "expression-tree.h"
#include "list.h"

int statement_assign_set_name(StatementPtr statement, char* var_name) {
    if (statement == nullptr || var_name == nullptr) return 1;
    const auto assign_statement = (AssignStatementPtr) statement->data;
    assign_statement->var_name = var_name;
    return 0;
}

int statement_assign_set_value(StatementPtr statement, ExpressionTreePtr value) {
    if (statement == nullptr || value == nullptr) return 1;
    const auto assign_statement = (AssignStatementPtr) statement->data;
    assign_statement->value = value;
    return 0;
}

/* --- condition statements --- */

int statement_if_set_condition(StatementPtr statement, ExpressionTreePtr condition) {
    if (statement==nullptr || condition==nullptr) return 1;
    const auto if_statement = (IfStatementPtr) statement->data;
    if_statement->condition = condition;
    return 0;
}

int statement_if_set_statements(StatementPtr statement, ListPtr statements) {
    if (statement==nullptr || statements==nullptr) return 1;
    const auto if_statement = (IfStatementPtr) statement->data;
    if_statement->statements = statements;
    return 0;
}

int statement_if_set_else_statements(StatementPtr statement, ListPtr else_statements) {
    if (statement==nullptr || else_statements == nullptr) return 1;
    const auto if_statement = (IfStatementPtr) statement->data;
    if_statement->else_statements = else_statements;
    return 0;
}

/* --- cycle statements --- */

int statement_while_set_condition(StatementPtr statement, ExpressionTreePtr condition) {
    if (statement==nullptr || condition == nullptr) return 1;
    const auto while_statement = (WhileStatementPtr) statement->data;
    while_statement->condition = condition;
    return 0;
}

int statement_while_set_statements(StatementPtr statement, ListPtr statements) {
    if (statement==nullptr || statements==nullptr) return 1;
    const auto while_statement = (WhileStatementPtr) statement->data;
    while_statement->statements = statements;
    return 0;
}

/* --- return statement --- */

int statement_return_set_value(StatementPtr statement, ExpressionTreePtr value) {
    if (statement==nullptr || value==nullptr) return 1;
    const auto return_statement = (ReturnStatementPtr) statement->data;
    return_statement->value = value;
    return 0;
}

/* --- statement initialization and destroy --- */

StatementPtr statement_init(StatementType type) {
    // alloc memory for statement
    const auto statement = (StatementPtr) malloc(sizeof(Statement));
    if (statement == nullptr) return nullptr;

    statement->type = type;
    statement->data = nullptr;
    return statement;
}

void statement_destroy(StatementPtr statement) {
    if (statement == nullptr) return;

    switch (statement->type) {
        case ST_VAR_DECL:
        case ST_VAR_DECL_ASSIGN:
        case ST_ASSIGN:
            const auto assign_statement = (AssignStatementPtr) statement->data;
            free(assign_statement->var_name);
            // if type is only declaration, then we end here
            if (statement->type == ST_VAR_DECL) break;
            expression_tree_destroy(assign_statement->value);
            break;
        case ST_LOOP_WHILE:
            const auto while_statement = (WhileStatementPtr) statement->data;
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