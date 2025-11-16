/**
 * @file parser.c
 * @brief Implementation of the IFJ25 language parser.
 *
 * This file contains the implementation of the syntactic analyzer. It uses a top-down
 * recursive descent approach for parsing the program structure and calls a
 * precedence parser for handling expressions. It builds an Abstract Syntax Tree (AST)
 * and manages symbol tables for variable and function scopes.
 *
 * @author Oleksandr Bondar
 */

#include "parser.h"

// Forward declarations for recursive descent functions
static int parse_program();

static int parse_prolog();

static int parse_class_body();

static int parse_function_definition();

static int parse_statement(StatementPtr statement);

static int parse_if_statement(StatementPtr statement);

static int parse_while_statement(StatementPtr statement);

static int parse_assignment_or_call(StatementPtr statement);

static int parse_return_statement(StatementPtr statement);

static int parse_variable_declaration(StatementPtr statement);

ParserState parser;

// --- Helper functions ---

/**
 * @brief Gets the next token from the list and updates the current token.
 */
static void get_next_token() {
    if ((size_t) parser.token_index < parser.token_list->count) {
        list_next(parser.token_list);
        parser.current_token = (Token *) list_get_data(parser.token_list);
        parser.token_index++;
    } else {
        // Reached the end of the token list
        parser.current_token = nullptr;
    }
}

/**
 * @brief Initializes the parser's state.
 * @param token_list The list of tokens from the scanner.
 */
void parser_init(List *token_list) {
    parser.token_list = token_list;
    parser.token_index = 0;
    parser.current_token = nullptr;

    // Initialize symbol tables
    parser.global_symtable = hash_table_init(100);
    parser.func_symtable = hash_table_init(100);
    list_init(&parser.local_symtable_list, DLL_TYPE_TABLE);

    get_next_token();
}

/**
 * @brief Frees resources used by the parser.
 */
static void parser_destroy() {
    hash_table_free(parser.global_symtable);
    hash_table_free(parser.func_symtable);
    list_free(parser.local_symtable_list);
}

// --- Main parsing logic ---

int parse(List *token_list) {
    parser_init(token_list);

    int result = parse_program();

    if (result == 0) {
        printf("Parsing successful.\\n");
    }

    parser_destroy();
    return result;
}

/**
 * @brief Parses the entire program.
 */
static int parse_program() {
    // Parse prolog
    int result = parse_prolog();
    if (result != 0) return result;

    // Expect 'class Program {'
    if (parser.current_token == NULL || parser.current_token->Data.keyword != KT_CLASS) return SYNTAX_ERROR;
    get_next_token();
    if (parser.current_token == NULL || parser.current_token->type != TT_ID || strcmp(
            parser.current_token->Data.str_value, "Program") != 0)
        return SYNTAX_ERROR;
    get_next_token();
    if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_LBRACE) return SYNTAX_ERROR;
    get_next_token();

    // Parse the body of the class (sequence of functions)
    result = parse_class_body();
    if (result != 0) return result;

    // Expect '}'
    if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RBRACE) return SYNTAX_ERROR;
    get_next_token();

    // Check for end of file
    if (parser.current_token != NULL) {
        // There should be nothing after the final '}'
        return SYNTAX_ERROR;
    }

    return 0; // Success
}

/**
 * @brief Parses the prolog of the source file.
 */
static int parse_prolog() {
    // 'import'
    if (parser.current_token == NULL || parser.current_token->type != TT_KEYWORD || parser.current_token->Data.keyword
        != KT_IMPORT) {
        return SYNTAX_ERROR;
    }
    get_next_token();


    // "ifj25"
    if (parser.current_token == NULL || parser.current_token->type != TT_STRING_LITERAL || strcmp(
            parser.current_token->Data.str_value, "ifj25")
        != 0) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // 'for'
    if (parser.current_token == NULL || parser.current_token->type != TT_KEYWORD || parser.current_token->Data.keyword
        != KT_FOR) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // 'Ifj'
    if (parser.current_token == NULL || parser.current_token->type != TT_ID || strcmp(
            parser.current_token->Data.str_value, "Ifj") !=
        0) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    return 0; // Success
}

/**
 * @brief Parses the body of the 'Program' class, which contains function definitions.
 */
static int parse_class_body() {
    while (parser.current_token != NULL && (parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol
                                            != ST_RBRACE)) {
        if (parser.current_token->type == TT_KEYWORD && parser.current_token->Data.keyword == KT_STATIC) {
            int result = parse_function_definition();
            if (result != 0) {
                return result;
            }
        } else {
            return SYNTAX_ERROR; // Unexpected token in class body
        }
    }
    return 0;
}

/**
 * @brief Parses a function definition, getter, or setter.
 */
static int parse_function_definition() {
    // Consume 'static'
    if (parser.current_token == NULL || parser.current_token->Data.keyword != KT_STATIC) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Get function/getter/setter name (identifier)
    if (parser.current_token == NULL || parser.current_token->type != TT_ID) {
        return SYNTAX_ERROR;
    }
    char *func_name = parser.current_token->Data.str_value;

    // Check for redefinition in the global function symbol table
    if (hash_table_find(parser.func_symtable, func_name) != NULL) {
        return 4; // SEMANTIC_ERROR_FUNCTION_REDEFINITION
    }
    get_next_token();

    // Check if it's a function, getter, or setter
    if (parser.current_token == NULL) return SYNTAX_ERROR;

    // Create a new symbol table for the function's scope
    hash_table *local_symtable = hash_table_init(20);
    list_append(parser.local_symtable_list, local_symtable);

    h_item *func_item = nullptr;
    int result = 0;

    // Getter `static id {}`
    if (parser.current_token->Data.symbol == ST_LBRACE) {
        func_item = hash_table_init_item(func_name, true, T_FUN, DT_NONE, false, 0, nullptr, nullptr);
        // Assuming getters return 'none' for now
        hash_table_insert(&parser.func_symtable, func_item);

        get_next_token(); // Consume '{'
        while (parser.current_token != NULL && parser.current_token->Data.symbol != ST_RBRACE) {
            StatementPtr statement = nullptr;
            result = parse_statement(statement);
            if (result != 0) break;
            // TODO: Add statement to function's AST node
        }
        if (result != 0) return result;
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RBRACE) return SYNTAX_ERROR;
        get_next_token(); // Consume '}'
    }
    // Setter `static id = (id) {}`
    else if (parser.current_token->type == TT_OPERATOR && parser.current_token->Data.operator_type == OT_ASSIGN) {
        get_next_token(); // Consume '='
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_LPAREN) return SYNTAX_ERROR;
        get_next_token(); // Consume '('
        if (parser.current_token == NULL || parser.current_token->type != TT_ID) return SYNTAX_ERROR;

        char *param_name = parser.current_token->Data.str_value;
        // TODO: Determine parameter type
        h_item *param_item = hash_table_init_item(param_name, true, T_VAR, DT_NONE, false, 0, nullptr, nullptr);
        hash_table_insert(&local_symtable, param_item);

        char **arg_names = malloc(sizeof(char *));
        arg_names[0] = param_name;
        DataType *arg_types = malloc(sizeof(DataType));
        arg_types[0] = DT_NONE; // Placeholder

        func_item = hash_table_init_item(func_name, true, T_FUN, DT_NONE, false, 1, arg_names, arg_types);
        hash_table_insert(&parser.func_symtable, func_item);

        get_next_token(); // Consume parameter id
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RPAREN) return SYNTAX_ERROR;
        get_next_token(); // Consume ')'
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_LBRACE) return SYNTAX_ERROR;
        get_next_token(); // Consume '{'
        while (parser.current_token != NULL && parser.current_token->Data.symbol != ST_RBRACE) {
            StatementPtr statement = nullptr;
            result = parse_statement(statement);
            if (result != 0) break;
            // TODO: Add statement to function's AST node
        }
        if (result != 0) return result;
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RBRACE) return SYNTAX_ERROR;
        get_next_token(); // Consume '}'
    }
    // Function `static id([params]) {}`
    else if (parser.current_token->Data.symbol == ST_LPAREN) {
        get_next_token(); // Consume '('

        List *arg_names_list;
        list_init(&arg_names_list, DLL_TYPE_UNKNOWN);
        List *arg_types_list;
        list_init(&arg_types_list, DLL_TYPE_UNKNOWN);

        bool first_param = true;
        while (parser.current_token != NULL && (parser.current_token->type != TT_SYMBOL || parser.current_token->Data.
                                                symbol != ST_RPAREN)) {
            if (!first_param) {
                if (parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol != ST_COMMA) {
                    list_free(arg_names_list);
                    list_free(arg_types_list);
                    return SYNTAX_ERROR; // Missing comma
                }
                get_next_token(); // Consume ','
            }

            if (parser.current_token == NULL || parser.current_token->type != TT_ID) {
                list_free(arg_names_list);
                list_free(arg_types_list);
                return SYNTAX_ERROR; // Expected parameter name
            }

            char *param_name = parser.current_token->Data.str_value;
            if (hash_table_find(local_symtable, param_name) != NULL) {
                list_free(arg_names_list);
                list_free(arg_types_list);
                return 4; // SEMANTIC_ERROR_VARIABLE_REDEFINITION
            }

            h_item *param_item = hash_table_init_item(param_name, true, T_VAR, DT_NONE, false, 0, nullptr, nullptr);
            hash_table_insert(&local_symtable, param_item);

            list_append(arg_names_list, param_name);
            DataType *type_placeholder = malloc(sizeof(DataType));
            *type_placeholder = DT_NONE; // We don't know the type yet
            list_append(arg_types_list, type_placeholder);

            first_param = false;
            get_next_token(); // Consume param id
        }

        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RPAREN) {
            list_free(arg_names_list);
            list_free(arg_types_list);
            return SYNTAX_ERROR; // Missing ')'
        }

        int arg_count = arg_names_list->count;
        char **arg_names = (char **) list_to_array(arg_names_list);
        DataType *arg_types = (DataType *) list_to_array(arg_types_list);
        list_free(arg_names_list);
        list_free(arg_types_list);

        func_item = hash_table_init_item(func_name, true, T_FUN, DT_NONE, false, arg_count, arg_names, arg_types);
        hash_table_insert(&parser.func_symtable, func_item);

        get_next_token(); // Consume ')'
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_LBRACE) return SYNTAX_ERROR;
        get_next_token(); // Consume '{'
        while (parser.current_token != NULL && parser.current_token->Data.symbol != ST_RBRACE) {
            StatementPtr statement = nullptr;
            result = parse_statement(statement);
            if (result != 0) break;
            // TODO: Add statement to function's AST node
        }
        if (result != 0) return result;
        if (parser.current_token == NULL || parser.current_token->Data.symbol != ST_RBRACE) return SYNTAX_ERROR;
        get_next_token(); // Consume '}'
    } else {
        return SYNTAX_ERROR; // Unrecognized syntax
    }

    // Destroy the local scope for the function
    list_delete_last(parser.local_symtable_list);
    hash_table_free(local_symtable);

    return 0;
}

/**
 * @brief Parses a single statement within a block.
 */
static int parse_statement(StatementPtr statement) {
    if (parser.current_token == NULL) return SYNTAX_ERROR;

    if (parser.current_token->type == TT_KEYWORD) {
        switch (parser.current_token->Data.keyword) {
            case KT_VAR:
                return parse_variable_declaration(statement);
            case KT_IF:
                return parse_if_statement(statement);
            case KT_WHILE:
                return parse_while_statement(statement);
            case KT_RETURN:
                return parse_return_statement(statement);
            default:
                return SYNTAX_ERROR;
        }
    }

    if (parser.current_token->type == TT_ID) {
        return parse_assignment_or_call(statement);
    }

    return SYNTAX_ERROR;
}

/**
 * @brief Parses an if-else statement.
 */
static int parse_if_statement(StatementPtr statement) {
    // Consume 'if'
    if (parser.current_token == NULL || parser.current_token->Data.keyword != KT_IF) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Expect '('
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_LPAREN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Parse the condition expression
    ExpressionTreePtr condition_expr = parse_expression(&parser);
    if (condition_expr == NULL) {
        return 6; // SEMANTIC_ERROR_EXPRESSION
    }

    // Expect ')'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_RPAREN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Expect '{'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_LBRACE) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Create the if statement
    statement = statement_init(ST_COND_IF);
    statement_if_set_condition(statement, condition_expr);

    // Parse the 'if' block
    hash_table *if_scope = hash_table_init(20);
    list_append(parser.local_symtable_list, if_scope);

    List *if_statements = malloc(sizeof(List));
    list_init(&if_statements, DLL_TYPE_STATEMENT);
    statement_if_set_statements(statement, if_statements);

    int result = 0;
    while (parser.current_token != NULL && (parser.current_token->type
                                            != TT_SYMBOL || parser.current_token->Data.symbol != ST_RBRACE)) {
        StatementPtr new_statement = nullptr;
        result = parse_statement(new_statement);
        if (result != 0) {
            list_delete_last(parser.local_symtable_list);
            hash_table_free(if_scope);
            return result;
        }
        list_append(if_statements, new_statement);
    }

    // Expect '}'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_RBRACE) {
        list_delete_last(parser.local_symtable_list);
        hash_table_free(if_scope);
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Destroy the 'if' scope
    list_delete_last(parser.local_symtable_list);
    hash_table_free(if_scope);

    // Check for 'else'
    if (parser.current_token != NULL && parser.current_token->type == TT_KEYWORD && parser.current_token->Data.keyword
        == KT_ELSE) {
        get_next_token(); // Consume 'else'

        // Expect '{'
        if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol
            != ST_LBRACE) {
            return SYNTAX_ERROR;
        }
        get_next_token();

        // Parse the 'else' block
        hash_table *else_scope = hash_table_init(20);
        list_append(parser.local_symtable_list, else_scope);

        List *else_statements = malloc(sizeof(List));
        list_init(&else_statements, DLL_TYPE_STATEMENT);
        statement_if_set_else_statements(statement, else_statements);

        while (parser.current_token != NULL && (parser.current_token->type != TT_SYMBOL || parser.current_token->Data.
                                                symbol != ST_RBRACE)) {
            StatementPtr new_statement = nullptr;
            result = parse_statement(new_statement);
            if (result != 0) {
                list_delete_last(parser.local_symtable_list);
                hash_table_free(else_scope);
                return result;
            }
            list_append(else_statements, new_statement);
        }

        // Expect '}'
        if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol
            != ST_RBRACE) {
            list_delete_last(parser.local_symtable_list);
            hash_table_free(else_scope);
            return SYNTAX_ERROR;
        }
        get_next_token();

        // Destroy the 'else' scope
        list_delete_last(parser.local_symtable_list);
        hash_table_free(else_scope);
    }

    return 0; // Success
}

/**
 * @brief Parses a while loop.
 */
static int parse_while_statement(StatementPtr statement) {
    // Consume 'while'
    if (parser.current_token == NULL || parser.current_token->type != TT_KEYWORD || parser.current_token->Data.keyword
        != KT_WHILE) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Expect '('
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_LPAREN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Parse the condition expression
    ExpressionTreePtr condition_expr = parse_expression(&parser);
    if (condition_expr == NULL) {
        return 6; // SEMANTIC_ERROR_EXPRESSION
    }

    // Expect ')'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_RPAREN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Expect '{'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_LBRACE) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Create the while statement
    statement = statement_init(ST_LOOP_WHILE);
    statement_while_set_condition(statement, condition_expr);

    // Parse the loop block
    hash_table *while_scope = hash_table_init(20);
    list_append(parser.local_symtable_list, while_scope);

    List *while_statements = malloc(sizeof(List));
    list_init(&while_statements, DLL_TYPE_STATEMENT);
    statement_while_set_statements(statement, while_statements);

    int result = 0;
    while (parser.current_token != NULL && (parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol
                                            != ST_RBRACE)) {
        StatementPtr new_statement = nullptr;
        result = parse_statement(new_statement);
        if (result != 0) {
            list_delete_last(parser.local_symtable_list);
            hash_table_free(while_scope);
            return result;
        }
        list_append(while_statements, new_statement);
    }

    // Expect '}'
    if (parser.current_token == NULL || parser.current_token->type != TT_SYMBOL || parser.current_token->Data.symbol !=
        ST_RBRACE) {
        list_delete_last(parser.local_symtable_list);
        hash_table_free(while_scope);
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Destroy the loop scope
    list_delete_last(parser.local_symtable_list);
    hash_table_free(while_scope);

    return 0; // Success
}

/**
 * @brief Parses an assignment or a function call.
 */
static int parse_assignment_or_call(StatementPtr statement) {
    // Get the identifier on the left-hand side.
    if (parser.current_token == NULL || parser.current_token->type != TT_ID) {
        return SYNTAX_ERROR;
    }
    char *var_name = parser.current_token->Data.str_value;
    bool is_global = (strncmp(var_name, "__", 2) == 0);

    h_item *var_item = nullptr;

    if (is_global) {
        // It's a global variable. Look for it only in the global symtable.
        var_item = hash_table_find(parser.global_symtable, var_name);
        if (var_item == NULL) {
            // Implicit declaration on first use. Add it to the table but mark it as not explicitly declared yet.
            // It implicitly has a 'null' value until first assignment.
            var_item = hash_table_init_item(var_name, false, T_VAR, DT_NULL, false, 0, nullptr, nullptr);
            hash_table_insert(&parser.global_symtable, var_item);
        }
    } else {
        // It's a local variable. Look in local scopes from innermost to outermost.
        if (parser.local_symtable_list->count > 0) {
            list_last(parser.local_symtable_list);
            for (size_t i = 0; i < parser.local_symtable_list->count; i++) {
                hash_table *current_scope = (hash_table *) list_get_data(parser.local_symtable_list);
                var_item = hash_table_find(current_scope, var_name);
                if (var_item != NULL) break;
                list_prev(parser.local_symtable_list);
            }
        }
        // If not in local scopes, it's an error as per language rules.
        if (var_item == NULL) {
            return 4; // SEMANTIC_ERROR_VARIABLE_UNDEFINED
        }
    }

    get_next_token();

    // Expect '='
    if (parser.current_token == NULL || parser.current_token->type != TT_OPERATOR || parser.current_token->Data.
        operator_type != OT_ASSIGN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Now that we are assigning to it, we can mark it as declared.
    var_item->declared = true;

    // TODO: Distinguish between function call and expression.
    // For now, assume it's always an expression.
    ExpressionTreePtr value_expr = parse_expression(&parser);
    if (value_expr == NULL) {
        return 6; // SEMANTIC_ERROR_EXPRESSION
    }

    // Create the assignment statement
    statement = statement_init(ST_ASSIGN);
    statement_assign_set_name(statement, var_name);
    statement_assign_set_value(statement, value_expr);

    return 0; // Success
}

/**
 * @brief Parses a return statement.
 */
static int parse_return_statement(StatementPtr statement) {
    // Consume 'return'.
    if (parser.current_token == NULL || parser.current_token->type != TT_KEYWORD || parser.current_token->Data.keyword
        != KT_RETURN) {
        return SYNTAX_ERROR;
    }
    get_next_token();

    // Parse the return value expression.
    ExpressionTreePtr value_expr = parse_expression(&parser);
    if (value_expr == NULL) {
        return 6; // SEMANTIC_ERROR_EXPRESSION
    }

    // Create the return statement
    statement = statement_init(ST_RETURN);
    statement_return_set_value(statement, value_expr);

    return 0; // Success
}

/**
 * @brief Parses a local variable declaration.
 */
static int parse_variable_declaration(StatementPtr statement) {
    // Consume 'var'.
    if (parser.current_token == NULL || parser.current_token->type != TT_KEYWORD || parser.current_token->Data.keyword
        != KT_VAR) {
        return SYNTAX_ERROR;
    }

    get_next_token();

    // Get the identifier.
    if (parser.current_token == NULL || parser.current_token->type != TT_ID) {
        return SYNTAX_ERROR;
    }
    char *var_name = parser.current_token->Data.str_value;

    // Global variables cannot be explicitly declared with 'var'.
    if (strncmp(var_name, "__", 2) == 0) {
        return 4; // SYNTAX_ERROR or a more specific semantic error
    }


    // Check for redefinition in the current scope.
    hash_table *current_scope = (hash_table *) list_get_data(parser.local_symtable_list);
    if (hash_table_find(current_scope, var_name) != NULL) {
        return 4; // SEMANTIC_ERROR_VARIABLE_REDEFINITION
    }

    get_next_token();

    ExpressionTreePtr value_expr = nullptr;
    StatementType stmt_type = ST_VAR_DECL;

    // Check for optional assignment.
    if (parser.current_token != NULL && parser.current_token->type == TT_OPERATOR && parser.current_token->Data.
        operator_type == OT_ASSIGN) {
        get_next_token(); // Consume '='
        value_expr = parse_expression(&parser);
        if (value_expr == NULL) {
            return 6; // SEMANTIC_ERROR_EXPRESSION
        }
        stmt_type = ST_VAR_DECL_ASSIGN;
    }

    // Add the new variable to the current symbol table.
    // TODO: Determine data type from expression.
    h_item *var_item = hash_table_init_item(var_name, true, T_VAR, DT_NONE, false, 0, nullptr, nullptr);
    hash_table_insert(&current_scope, var_item);

    // Create the statement.
    statement = statement_init(stmt_type);
    statement_assign_set_name(statement, var_name);
    if (value_expr != NULL) {
        statement_assign_set_value(statement, value_expr);
    }

    return 0; // Success
}

/**
 * @brief Converts a generic list to a C-style array.
 * @param list The list to convert.
 * @return A dynamically allocated array containing the list elements. The caller is responsible for freeing this memory.
 */
static void *list_to_array(List *list) {
    if (list == NULL || list->count == 0) {
        return NULL;
    }

    size_t element_size;
    bool is_pointer_type = false;
    if (list->type == DLL_TYPE_UNKNOWN) {
        element_size = sizeof(char *);
        is_pointer_type = true;
    } else if (list->type == DLL_TYPE_UNKNOWN) {
        element_size = sizeof(DataType);
    } else {
        return NULL; // Unsupported list type
    }

    void *array = malloc(list->count * element_size);
    if (array == NULL) {
        return NULL; // Allocation failed
    }

    list_first(list);
    for (size_t i = 0; i < list->count; i++) {
        void *data = list_get_data(list);
        if (is_pointer_type) {
            // The list stores pointers (like char*), so the array should store these pointers.
            ((void **) array)[i] = data;
        } else {
            // The list stores pointers to data (like DataType*), so we dereference to get the value.
            memcpy((char *) array + i * element_size, data, element_size);
        }
        list_next(list);
    }

    return array;
}
