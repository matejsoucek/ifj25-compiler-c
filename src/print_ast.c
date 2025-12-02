//
// Created by gamea on 19.11.2025.
//

#include "print_ast.h"

// --- Forward declarations for printing ---
void print_expression_tree(ExpressionTreePtr tree, int indent);

void print_statement(StatementPtr statement, int indent);

void print_statement_list(ListPtr list, int indent);

void print_function(FunctionPtr function, int indent);

void print_hash_table(hash_table *htab, int indent, const char *title);

void print_param_list(ListPtr list, int indent);

void print_indent(int indent);

// --- Helper functions for printing enums ---
const char *item_type_to_string(ItemType type) {
    switch (type) {
        case T_VAR: return "VAR";
        case T_FUN: return "FUN";
        case T_CONST: return "CONST";
        case T_NONE: return "NONE";
        case T_SETTER: return "SETTER";
        case T_GETTER: return "GETTER";
        default: return "UNKNOWN";
    }
}

const char *data_type_to_string(DataType type) {
    switch (type) {
        case DT_NONE: return "NONE";
        case DT_NUM: return "NUM";
        case DT_STRING: return "STRING";
        case DT_NULL: return "NULL";
        case DT_BOOL: return "BOOL";
        default: return "UNKNOWN";
    }
}

const char *expression_type_to_string(ExpressionType type) {
    switch (type) {
        case VARIABLE: return "VARIABLE";
        case TYPE: return "TYPE";
        case OPERATOR: return "OPERATOR";
        case FUNCALL: return "FUNCALL";
        case BUILDIN_FUNCALL: return "BUILDIN_FUNCALL";
        case NUMBER_INT: return "NUMBER_INT";
        case NUMBER_FLOAT: return "NUMBER_FLOAT";
        case STRING: return "STRING";
        case BOOLEAN: return "BOOLEAN";
        case NULL_VALUE: return "NULL_VALUE";
        default: return "UNKNOWN_TYPE";
    }
}

// --- Printing implementations ---

void print_indent(int indent) {
    for (int i = 0; i < indent; ++i) {
        printf("  ");
    }
}

void print_expression_tree(ExpressionTreePtr tree, int indent) {
    if (tree == NULL) {
        return;
    }
    print_indent(indent);
    printf("Expr(type: %s, const: %s) ", expression_type_to_string(tree->type), tree->is_constant ? "true" : "false");

    switch (tree->type) {
        case VARIABLE: printf("name: %s\n", tree->data.var_name);
            break;
        case NUMBER_INT: printf("value: %d\n", (int) tree->data.num_value);
            break;
        case NUMBER_FLOAT: printf("value: %f\n", tree->data.num_value);
            break;
        case STRING: printf("value: \"%s\"\n", tree->data.str_value);
            break;
        case BOOLEAN: printf("value: %s\n", tree->data.bool_value ? "true" : "false");
            break;
        case NULL_VALUE: printf("value: null\n");
            break;
        case OPERATOR: printf("op: %d\n", tree->data.operator_type);
            break;
        case FUNCALL:
            printf("name: %s\n", tree->data.function_ptr->function_name);
            print_indent(indent + 1);
            printf("Arguments:\n");
            if (tree->data.function_ptr->arguments->count == 0) {
                printf("(empty)\n");
            }
            list_first(tree->data.function_ptr->arguments);
            while (list_is_active(tree->data.function_ptr->arguments)) {
                print_expression_tree((ExpressionTreePtr) list_get_data(tree->data.function_ptr->arguments),
                                      indent + 2);
                list_next(tree->data.function_ptr->arguments);
            }
            break;
        default: printf("\n");
            break;
    }

    if (tree->left) {
        print_indent(indent);
        printf("L: \n");
        print_expression_tree(tree->left, indent + 1);
    }
    if (tree->right) {
        print_indent(indent);
        printf("R: \n");
        print_expression_tree(tree->right, indent + 1);
    }
}

void print_statement(StatementPtr statement, int indent) {
    if (statement == NULL) return;
    print_indent(indent);

    switch (statement->type) {
        case ST_VAR_DECL:
        case ST_VAR_DECL_ASSIGN:
        case ST_ASSIGN: {
            auto assign_stmt = (AssignStatementPtr) statement->data;
            printf("%s: %s\n", statement->type == ST_VAR_DECL
                                   ? "VAR_DECL"
                                   : (statement->type == ST_ASSIGN ? "ASSIGN" : "VAR_DECL_ASSIGN"),
                   assign_stmt->var_name);
            if (assign_stmt->value) {
                print_expression_tree(assign_stmt->value, indent + 1);
            }
            break;
        }
        case ST_LOOP_WHILE: {
            auto while_stmt = (WhileStatementPtr) statement->data;
            printf("WHILE:\n");
            print_indent(indent + 1);
            printf("Condition:\n");
            print_expression_tree(while_stmt->condition, indent + 2);
            print_indent(indent + 1);
            printf("Body:\n");
            print_statement_list(while_stmt->statements, indent + 2);
            break;
        }
        case ST_COND_IF: {
            auto if_stmt = (IfStatementPtr) statement->data;
            printf("IF:\n");
            print_indent(indent + 1);
            printf("Condition:\n");
            print_expression_tree(if_stmt->condition, indent + 2);
            print_indent(indent + 1);
            printf("Then:\n");
            print_statement_list(if_stmt->statements, indent + 2);
            if (if_stmt->else_statements) {
                print_indent(indent + 1);
                printf("Else:\n");
                print_statement_list(if_stmt->else_statements, indent + 2);
            }
            break;
        }
        case ST_RETURN: {
            auto return_stmt = (ReturnStatementPtr) statement->data;
            printf("RETURN:\n");
            print_expression_tree(return_stmt->value, indent + 1);
            break;
        }
        case ST_BLOCK: {
            auto block_stmt = (BlockStatementPtr) statement->data;
            printf("BLOCK:\n");
            print_statement_list(block_stmt->statements, indent + 1);
            break;
        }
        default:
            printf("Unknown Statement\n");
            break;
    }
}

void print_statement_list(ListPtr list, int indent) {
    if (list == NULL || list_is_empty(list)) {
        print_indent(indent);
        printf("(empty)\n");
        return;
    }
    list_first(list);
    while (list_is_active(list)) {
        print_statement((StatementPtr) list_get_data(list), indent);
        list_next(list);
    }
}

void print_hash_table(hash_table *htab, int indent, const char *title) {
    print_indent(indent);
    printf("%s (size: %zu, capacity: %zu):\n", title, htab->size, htab->arr_size);
    if (htab->size == 0) {
        print_indent(indent + 1);
        printf("(empty)\n");
        return;
    }
    for (size_t i = 0; i < htab->arr_size; i++) {
        if (htab->items[i] != NULL) {
            h_item *item = htab->items[i];
            print_indent(indent + 1);
            printf("Item '%s': defined=%s, type=%s, dtype=%s, argc=%d\n",
                   item->key, item->defined ? "true" : "false",
                   item_type_to_string(item->i_type), data_type_to_string(item->d_type), item->argc);
        }
    }
}

void print_param_list(ListPtr list, int indent) {
    print_indent(indent);
    printf("Parameters (count: %zu):\n", list ? list->count : 0);
    if (list == NULL || list_is_empty(list)) {
        print_indent(indent + 1);
        printf("(empty)\n");
        return;
    }
    list_first(list);
    while (list_is_active(list)) {
        auto token = (TokenPtr) list_get_data(list);
        print_indent(indent + 1);
        if (token && token->Data.str_value) {
            printf("Param: %s\n", token->Data.str_value);
        } else {
            printf("Param: (invalid token)\n");
        }
        list_next(list);
    }
}

void print_function(FunctionPtr function, int indent) {
    if (function == NULL) return;
    print_indent(indent);
    printf("Function: %s\n", function->name);
    if (function->params) {
        print_param_list(function->params, indent + 1);
    }
    if (function->local_variables) {
        print_hash_table(function->local_variables, indent + 1, "Local Variables");
    }
    print_indent(indent + 1);
    printf("Body:\n");
    print_statement_list(function->body, indent + 2);
}

void print_ast(ASTPtr ast) {
    if (ast == NULL) {
        printf("AST is NULL\n");
        return;
    }
    printf("--- AST Structure ---\n");
    if (ast->global_variables) {
        print_hash_table(ast->global_variables, 0, "Global Variables");
    }
    if (ast->functions && !list_is_empty(ast->functions)) {
        printf("Functions:\n");
        list_first(ast->functions);
        while (list_is_active(ast->functions)) {
            print_function((FunctionPtr) list_get_data(ast->functions), 1);
            list_next(ast->functions);
        }
    }
    if (ast->main_function) {
        printf("Main Function:\n");
        print_function(ast->main_function, 1);
    }
    printf("--- End AST Structure ---\n");
}
