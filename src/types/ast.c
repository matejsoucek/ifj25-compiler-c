//
// Created by gamea on 16.11.2025.
//

#include "ast.h"

// --- Declare functions

astPtr init_ast() {
    astPtr ast = (astPtr) malloc(sizeof(ast));

    ast->global_variables = hash_table_init(50);
    list_init(&(ast->functions), DLL_TYPE_UNKNOWN);
    ast->main_function = nullptr;

    return ast;
}

int destroj_ast(astPtr ast) {
    int result = hash_table_free(ast->global_variables);

    list_free(ast->functions);

    free_function(ast, "main");

    return 0;
}

int add_global_variable(astPtr ast, h_item *global_variable) {
    //: TODO
    //placeholder
    if (ast != nullptr && global_variable != nullptr) {
    }
    return 0;
}

int add_function(astPtr ast, h_item *function, hash_table *local_variables, ListPtr body) {
    FunctionPtr new_function = (FunctionPtr) malloc(sizeof(Function));
    new_function->name = malloc(sizeof(char) * strlen(function->key) + 1);
    strcpy(new_function->name, function->key);

    new_function->params = hash_table_init(10);
    for (int i = 0; i < function->argc; i++) {
        h_item *param = hash_table_init_item(function->arg_names[i], true, T_NONE,
                                             function->arg_types[i], false, 0, nullptr, nullptr);
        hash_table_insert(&(new_function->params), param);
    }

    hash_table *locals = hash_table_init(local_variables->arr_size);
    locals->size = local_variables->size;

    for (size_t i = 0; i < local_variables->arr_size; i++) {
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

int free_function(astPtr ast, char *name) {
    list_free(ast->functions);
    FunctionPtr function = nullptr;
    while (list_is_active(ast->functions)) {
        function = list_get_data(ast->functions);

        if (strcmp(function->name, name) != 0) { list_next(ast->functions); } else { break; }
    }

    if (function == nullptr) return 1;

    int result = hash_table_free(function->params);

    free(function->name);

    hash_table_free(function->local_variables);

    list_free(function->body);

    return 0;
}

int clear_functions(astPtr ast) {
    return 0;
}

// --- End declare functions
