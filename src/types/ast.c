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

    if (result != 1) return 1;

    list_free(ast->functions);

    if (ast->main_function != nullptr) {
        free(ast->main_function->name);
        hash_table_free(ast->main_function->params);
        hash_table_free(ast->main_function->local_variables);
        list_free(ast->main_function->body);
        free(ast->main_function);
    }

    return 0;
}

int add_global_variable(ASTPtr ast, h_item *global_variable) {
    h_item *new_item = hash_table_init_item(global_variable->key, global_variable->declared, global_variable->i_type,
                                            global_variable->d_type, global_variable->is_float, global_variable->argc,
                                            nullptr, nullptr);

    hash_table_insert(&(ast->global_variables), new_item);

    return 0;
}

int add_function(ASTPtr ast, h_item *function, hash_table *local_variables, ListPtr body) {
    FunctionPtr new_function = (FunctionPtr) malloc(sizeof(Function));
    if (new_function == nullptr) return 1;

    new_function->name = malloc(sizeof(char) * strlen(function->key) + 1);
    if (new_function->name == nullptr) return 1;

    strcpy(new_function->name, function->key);

    new_function->params = hash_table_init(10);
    for (int i = 0; i < function->argc; i++) {
        h_item *param = hash_table_init_item(function->arg_names[i], true, T_NONE,
                                             function->arg_types[i], false, 0, nullptr, nullptr);
        hash_table_insert(&(new_function->params), param);
    }


    new_function->local_variables = hash_table_init(local_variables->arr_size);
    new_function->local_variables->size = local_variables->size;

    for (size_t i = 0; i < local_variables->arr_size; i++) {
        if (local_variables->items[i] == nullptr) { continue; }
        h_item *var = hash_table_init_item(local_variables->items[i]->key, local_variables->items[i]->declared,
                                           local_variables->items[i]->i_type,
                                           local_variables->items[i]->d_type, local_variables->items[i]->is_float,
                                           local_variables->items[i]->argc, nullptr, nullptr);
        hash_table_insert(&(new_function->local_variables), var);
    }

    new_function->body = body;

    list_append(ast->functions, new_function);

    return 0;
}

int free_function(ASTPtr ast, char *name) {
    FunctionPtr function = nullptr;
    list_first(ast->functions);
    while (list_is_active(ast->functions)) {
        function = list_get_data(ast->functions);

        if (strcmp(function->name, name) != 0) { list_next(ast->functions); } else { break; }
    }

    if (function == nullptr) return 1;

    int result = hash_table_free(function->params);
    if (result != 1) return 1;

    free(function->name);

    result = hash_table_free(function->local_variables);
    if (result != 1) return 1;

    list_free(function->body);

    list_delete_active(ast->functions);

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
