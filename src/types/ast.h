//
// Created by gamea on 16.11.2025.
//

#ifndef IFJ25_COMPILER_AST_H
#define IFJ25_COMPILER_AST_H

#include "parser/parser.h"
#include "parser/symtable.h"
#include "types/list.h"
#include <string.h>
#include "types/expression-tree.h"

typedef struct function_item {
    char *name;
    hash_table *params;
    hash_table *local_variables;
    ListPtr body; // list of trees with code
} Function, *FunctionPtr;

typedef struct ast {
    hash_table *global_variables;
    ListPtr functions; // list with functions
    Function *main_function; // with no params (params = nullptr)
} ast, *astPtr;

// --- Define functions

astPtr init_ast();

int add_global_variable(astPtr ast, h_item *global_variable);

int add_function(astPtr ast, h_item *function, hash_table *local_variables, ListPtr body);

int destroj_ast(astPtr ast);

int free_function(astPtr ast, char *name);

int clear_functions(astPtr ast);

// --- End define functions

#endif //IFJ25_COMPILER_AST_H
