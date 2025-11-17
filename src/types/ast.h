//
// Created by gamea on 16.11.2025.
//

#ifndef IFJ25_COMPILER_AST_H
#define IFJ25_COMPILER_AST_H

#include "parser/symtable.h"
#include "types/list.h"
#include <stdlib.h>
#include <string.h>
#include "types/expression-tree.h"

typedef struct function_item {
    char *name;
    hash_table *params;
    hash_table *local_variables;
    ListPtr body; // list of statements
} Function, *FunctionPtr;

typedef struct ast {
    hash_table *global_variables;
    ListPtr functions; // list with functions
    Function *main_function; // with no params (params = nullptr)
} AST, *ASTPtr;

// --- Define functions

ASTPtr init_ast();

int add_global_variable(ASTPtr ast, h_item *global_variable);

int add_function(ASTPtr ast, h_item *function, hash_table *local_variables, ListPtr body);

int destroy_ast(ASTPtr ast);

int free_function(FunctionPtr function);

int clear_functions(ASTPtr ast);

// --- End define functions

#endif //IFJ25_COMPILER_AST_H
