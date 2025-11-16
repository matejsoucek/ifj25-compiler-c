/**
 * @file parser.h
 * @brief Header file for the parser.
 *
 * This file contains the public interface of the parser. The parser is responsible for
 * syntactic analysis of the token stream and for building the Abstract Syntax Tree (AST).
 *
 * @author Oleksandr Bondar
 */

#ifndef PARSER_H
#define PARSER_H

#include "../types/list.h"
#include "parser/symtable.h"
#include "../types/statement.h"
#include "symtable.h"
#include "../error_codes.h"
#include "precedence_analysis.h"
#include "../types/token.h"
#include "../types/parser-token.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * @struct ParserState
 * @brief Holds all state information for the parser.
 *
 * This structure encapsulates the token stream, symbol tables, and current
 * parsing position, allowing the state to be passed between parsing functions.
 */
typedef struct {
    List *token_list; // List of tokens from the scanner.
    Token *current_token; // The current token being processed.
    int token_index; // The index of the current token in the list.

    hash_table *global_symtable; // Symbol table for global variables.
    hash_table *func_symtable; // Symbol table for functions, getters, and setters.
    List *local_symtable_list; // A list of symbol tables for nested local scopes.
} ParserState;


void parser_init(List *token_list);

/**
 * @brief Main parsing function.
 *
 * This function orchestrates the entire parsing process. It takes a list of tokens
 * from the scanner, performs syntactic analysis according to the IFJ25 language grammar,
 * and constructs an Abstract Syntax Tree (AST) representing the program's structure.
 *
 * The parser uses a combination of recursive descent for program structure and
 * precedence analysis for expressions. It also manages symbol tables for different scopes.
 *
 * @param token_list A list of tokens produced by the lexical analyzer.
 * @param ast_root A pointer that will be updated to point to the root of the generated AST.
 *                 The AST is a list of statements (functions, global variables).
 * @return An error code from error_codes.h. Returns 0 on success.
 */
int parse(List *token_list);

static int parse_return_statement(StatementPtr statement);

static int parse_variable_declaration(StatementPtr statement);

static void *list_to_array(List *list);

ParserState parser;

// --- Helper functions ---
// ...existing code...

#endif // PARSER_H
