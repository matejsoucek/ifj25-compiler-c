//
// Created by gamea on 16.11.2025.
//

#ifndef IFJ25_COMPILER_AST_H
#define IFJ25_COMPILER_AST_H

#include "parser/symtable.h"
#include "types/list.h"
#include "types/expression-tree.h"

typedef struct function_item {
    ListPtr params;
    ListPtr local_variables;
    ListPtr body; // list of trees with code
} function;

typedef struct ast {
    hash_table *global_variables;
    ListPtr functions; // list with functions
    function *main_function; // with no params (params = nullptr)
} ast;

// --- Define functions

int add_global_variable();

int add_function();

int add_main();

// --- End define functions

#endif //IFJ25_COMPILER_AST_H
