//
// Created by author Oleksandr Bondar on 16.11.2025.
//

#include "ast.h"

#include "error_codes.h"

// --- Declare functions

ASTPtr init_ast() {
    ASTPtr ast = (ASTPtr) malloc(sizeof(AST));
    if (ast == nullptr) return nullptr;

    ast->global_variables = hash_table_init(50);
    list_init(&(ast->functions), DLL_TYPE_FUNCTION);
    ast->main_function = nullptr;

    return ast;
}

int destroy_ast(ASTPtr ast) {
    int result = hash_table_free(ast->global_variables);

    if (result != 1) exit(INTERNAL_ERROR);

    list_free(ast->functions);

    free(ast);
    ast = nullptr;

    return 0;
}

int add_global_variable(ASTPtr ast, h_item *global_variable) {
    h_item *new_item = hash_table_init_item(global_variable->key, global_variable->defined, global_variable->i_type,
                                            global_variable->d_type, global_variable->is_float, global_variable->argc,
                                            nullptr, nullptr);

    hash_table_insert(&(ast->global_variables), new_item);

    return 0;
}

int add_function(ASTPtr ast, FunctionPtr function) {
    if (function == nullptr || ast == nullptr) exit(1);

    if (strcmp(function->name, "main0") == 0 && function->params->count == 0) {
        ast->main_function = function;
    }
    return 0;
}

int free_function(FunctionPtr function) {
    if (function == nullptr) return 0;

    if (function->name != nullptr) {
        free(function->name);
        function->name = nullptr;
    }
    list_free(function->params);
    hash_table_free(function->local_variables);
    list_free(function->body);

    free(function);
    function = nullptr;

    return 0;
}

int clear_functions(ASTPtr ast) {
    list_first(ast->functions);
    while (list_is_active(ast->functions)) {
        if (((FunctionPtr) list_get_data(ast->functions))->name != nullptr) {
            free(((FunctionPtr) list_get_data(ast->functions))->name);
            ((FunctionPtr) list_get_data(ast->functions))->name = nullptr;
        }
        if (((FunctionPtr) list_get_data(ast->functions))->params != nullptr) {
            list_free(((FunctionPtr) list_get_data(ast->functions))->params);
            ((FunctionPtr) list_get_data(ast->functions))->params = nullptr;
        }
        if (((FunctionPtr) list_get_data(ast->functions))->local_variables != nullptr) {
            hash_table_free(((FunctionPtr) list_get_data(ast->functions))->local_variables);
            ((FunctionPtr) list_get_data(ast->functions))->local_variables = nullptr;
        }
        if (((FunctionPtr) list_get_data(ast->functions))->body != nullptr) {
            list_free(((FunctionPtr) list_get_data(ast->functions))->body);
            ((FunctionPtr) list_get_data(ast->functions))->body = nullptr;
        }
        if (ast->functions != nullptr) {
            free(list_get_data(ast->functions));
            ast->functions = nullptr;
        }

        list_next(ast->functions);
    }
    list_free(ast->functions);
    ast->functions = nullptr;
    return 0;
}


// --- End declare functions
