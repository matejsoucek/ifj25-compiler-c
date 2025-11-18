//
// Created by gamea on 16.11.2025.
//

#include "ast.h"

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

    if (result != 1) exit(1);

    list_free(ast->functions);

    if (ast->main_function != nullptr) {
        free(ast->main_function->name);
        hash_table_free(ast->main_function->params);
        hash_table_free(ast->main_function->local_variables);
        list_free(ast->main_function->body);
        free(ast->main_function);
    }

    free(ast);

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

    if (strcmp(function->name, "main") == 0) {
        // main can not have parameters
        if (function->params->size != 0) exit(1);

        ast->main_function = function;
    } else {
        list_append(ast->functions, function);
    }
    return 0;
}

int free_function(FunctionPtr function) {
    free(function->name);
    hash_table_free(function->params);
    hash_table_free(function->local_variables);
    list_free(function->body);

    free(function);

    return 0;
}

int clear_functions(ASTPtr ast) {
    list_first(ast->functions);
    while (list_is_active(ast->functions)) {
        free(((FunctionPtr) list_get_data(ast->functions))->name);
        hash_table_free(((FunctionPtr) list_get_data(ast->functions))->params);
        hash_table_free(((FunctionPtr) list_get_data(ast->functions))->local_variables);
        list_free(((FunctionPtr) list_get_data(ast->functions))->body);
        free(list_get_data(ast->functions));

        list_next(ast->functions);
    }
    list_free(ast->functions);
    return 0;
}


// --- End declare functions
