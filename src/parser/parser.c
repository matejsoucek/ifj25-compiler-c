/*Parser

author Oleksandr Bondar
*/

#include "parser.h"

#include <stdio.h>

#include "precedence_analysis.h"
#include "types/statement.h"

// --- Define functions ---

int parse_prolog(ParserPtr parser);

int parse_class_body(ParserPtr parser);

FunctionPtr parse_function_definition(ParserPtr parser);

int parser_save_local_variables(ParserPtr parser);

AssignStatementPtr parse_variable_declaration(ParserPtr parser);

IfStatementPtr parse_if_statement(ParserPtr parser);

WhileStatementPtr parse_while_statement(ParserPtr parser);

ReturnStatementPtr parse_return_statement(ParserPtr parser);

int parse_break_statement(ParserPtr parser);

//: TODO how is token after dot is look like
int parse_ifj_function(ParserPtr parser);

int parse_function_call(ParserPtr parser);

void *parse_statement(ParserPtr parser);

ListPtr parse_block(ParserPtr parser);

AssignStatementPtr parse_variable_definition(ParserPtr parser, h_item *variable);

int parse_parameters(ParserPtr parser, ListPtr params);

BlockStatementPtr parse_block_statement(ParserPtr parser);

// --- End define functions ---

ParserPtr init_parser(ListPtr tokens) {
    ParserPtr parser = (ParserPtr) malloc(sizeof(Parser));
    if (parser == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    parser->tokens = tokens;
    parser->ast = init_ast();
    parser->global_table = hash_table_init(100);
    list_init(&(parser->local_tables_list), DLL_TYPE_TABLE);

    return parser;
}

void parser_destroy(ParserPtr parser) {
    if (parser == nullptr) return;

    int result = hash_table_free(parser->global_table);
    if (result != 1) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    list_free(parser->local_tables_list);
    list_free(parser->tokens);
    destroy_ast(parser->ast);

    free(parser);
    parser = nullptr;
}

char *int_to_string(int value) {
    char tmp[20];
    int len = snprintf(tmp, sizeof(tmp), "%d", value);

    char *str = malloc(len + 1);
    if (!str) return nullptr;

    snprintf(str, len + 1, "%d", value);
    return str;
}

char *name_scope(ParserPtr parser, const char *name, const int scope) {
    size_t len_name = strlen(name);
    char *scope_str = int_to_string(scope);
    size_t len_scope = strlen(scope_str);

    char *out = malloc(len_name + len_scope + 1);
    if (!out) return NULL;

    snprintf(out, len_name + len_scope + 1, "%s%s", name, scope_str);

    free(scope_str);
    scope_str = nullptr;

    h_item *variable = hash_table_find(((FunctionPtr) (parser->ast->functions->last->data))->local_variables, out, 0);

    if (variable != nullptr) {
        out = name_scope(parser, out, scope);
    }

    return out;
}

char *concat(const char *s1, const char *s2) {
    size_t len1 = strlen(s1);
    size_t len2 = strlen(s2);

    char *result = malloc(len1 + len2 + 1);
    if (result == NULL) {
        return nullptr;
    }

    strcpy(result, s1);
    strcat(result, s2);

    return result;
}

// --- Declare functions

ListPtr parse_block(ParserPtr parser) {
    // while for parsing code
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // must be <EOL> after every block open : {
    if (((Token *) (parser->tokens->active->data))->type != TT_EOL) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    // skip <EOL>
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    ListPtr *statements = malloc(sizeof(ListPtr));
    if (statements == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }
    list_init(statements, DLL_TYPE_STATEMENT);

    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RBRACE) {
        void *statement = parse_statement(parser);
        if (statement == nullptr) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }


        // must be <EOL> after every statement
        if (((Token *) (parser->tokens->active->data))->type != TT_EOL) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        // skip <EOL>
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        list_append(*statements, statement);
    }

    // skip : }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    ListPtr block = *statements;

    free(statements);
    statements = nullptr;

    return block;
}

int parse_program(ParserPtr parser) {
    list_first(parser->tokens);

    int result = parse_prolog(parser);
    if (result != 0) return result;

    result = parse_class_body(parser);
    if (result != 0) {
        parser_destroy(parser);
        return result;
    }

    if (hash_table_find(parser->global_table, "main0", 0) == nullptr) {
        parser_destroy(parser);
        return SYNTAX_ERROR;
    }

    free(parser->ast->main_function->name);
    parser->ast->main_function->name = nullptr;

    parser->ast->main_function->name = strdup("main");

    for (size_t i = 0; i < parser->global_table->arr_size; i++) {
        if (parser->global_table->items[i] != nullptr) {
            if (parser->global_table->items[i]->defined == false) {
                return SEMANTIC_UNDEFINED_ERROR;
            }
        }
    }

    return 0;
}

int parse_prolog(ParserPtr parser) {
    // import
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD || ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IMPORT) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // "ifj25"
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_STRING_LITERAL || strcmp(
            ((Token *) (parser->tokens->active->data))->
            Data.str_value, "ifj25") != 0) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // for
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD || ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_FOR) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // Ifj
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD || ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IFJ) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // must be <EOL> after every  import
    if (((Token *) (parser->tokens->active->data))->type != TT_EOL) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    // skip <EOL>
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    return 0;
}

int parse_class_body(ParserPtr parser) {
    // class
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD || ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_CLASS) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // Program
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_ID || strcmp(((Token *) (parser->tokens->active->data))->
                                                                            Data.str_value, "Program")) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // {
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))->
        Data.symbol != ST_LBRACE) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // must be <EOL> after every : {
    if (((Token *) (parser->tokens->active->data))->type != TT_EOL) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    // skip <EOL>
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    char *global_setter = "!set";
    h_item *setter = hash_table_init_item(global_setter, true, T_CONST, DT_NONE, false,
                                          0, nullptr, nullptr);
    int result = hash_table_insert(&(parser->global_table), setter);
    if (result < -1) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }
    if (result == -1) {
        hash_table_free_item(setter);
    }
    setter = hash_table_init_item(global_setter, true, T_CONST, DT_NONE, false,
                                  0, nullptr, nullptr);
    result = hash_table_insert(&(parser->ast->global_variables), setter);
    if (result < -1) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }
    if (result == -1) {
        hash_table_free_item(setter);
    }

    // main while for parsing functions
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))->
           Data.symbol != ST_RBRACE) {
        // static for every function
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD || ((Token *) (parser->tokens->active->data))
            ->
            Data.keyword != KT_STATIC) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        FunctionPtr function = parse_function_definition(parser);

        add_function(parser->ast, function);

        // must be <EOL> after every function definition
        if (((Token *) (parser->tokens->active->data))->type != TT_EOL) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        // skip <EOL>
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
    }

    // }
    list_next(parser->tokens);
    // nothing can be out of class
    // skip <EOL> if it is here
    if (((Token *) (parser->tokens->active->data))->type == TT_EOL) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_EOF) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    return 0;
}

int parse_parameters(ParserPtr parser, ListPtr params) {
    // while for parsing parameters
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RPAREN) {
        // Must be identifier
        if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;
        char *new_name = name_scope(parser, name, parser->local_tables_list->count);
        h_item *variable = hash_table_init_item(new_name, true, T_VAR, DT_NONE,
                                                false, 0, nullptr, nullptr);
        TokenPtr variable2 = token_init_string(0, new_name);
        free(new_name);
        new_name = nullptr;

        list_last(parser->local_tables_list);
        hash_table **table = malloc(sizeof(hash_table *));
        *table = list_get_data(parser->local_tables_list);
        int result = hash_table_insert(table, variable);
        list_set_data(parser->local_tables_list, *table);
        free(table);
        table = nullptr;
        if (result < 0) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }
        result = list_append(params, variable2);
        if (result < 0) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }

        // Must be , or nothing
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->
                data))->
            Data.symbol != ST_COMMA) {
            break;
        } else {
            // skip comma
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }
        }
    }

    return 0;
}

FunctionPtr parse_function_definition(ParserPtr parser) {
    // identifier
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // first table in local tables list is for parameters
    list_append(parser->local_tables_list, hash_table_init(10));

    FunctionPtr main_function = malloc(sizeof(Function));
    if (main_function == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    /*Add function to functions list in ast, so I can
    save all locals parameters from scope even before I delete this scope*/
    list_append(parser->ast->functions, main_function);

    main_function->body = nullptr;

    // initialize local_variables table for function
    main_function->local_variables = hash_table_init(50);

    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    // function parse : (
    if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LPAREN) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        // parse parameters //: TODO type check
        list_init(&(main_function->params), DLL_TYPE_TOKEN);
        parse_parameters(parser, main_function->params);
        DataType *arg_types = malloc(sizeof(DataType) * main_function->params->count);
        char **arg_names = malloc(sizeof(char *) * main_function->params->count);
        list_first(main_function->params);
        int idx = 0;
        while (list_is_active(main_function->params)) {
            char *param = malloc(
                sizeof(char) * strlen(((TokenPtr) list_get_data(main_function->params))->Data.str_value) + 1);
            if (param == nullptr) {
                parser_destroy(parser);
                exit(INTERNAL_ERROR);
            }
            strcpy(param, ((TokenPtr) list_get_data(main_function->params))->Data.str_value);
            arg_names[idx] = param;
            arg_types[idx] = DT_NONE;
            list_next(main_function->params);
            idx++;
        }
        // )
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        // Check in symtable and add Function if not declared yet
        char *int_string = int_to_string(main_function->params->count);
        char *concat_name = concat(name, int_string);
        free(int_string);
        int_string = nullptr;
        h_item *function = hash_table_init_item
        (concat_name, true, T_FUN, DT_NONE, false,
         main_function->params->count, arg_names, arg_types);
        free(concat_name);
        concat_name = nullptr;
        int result = hash_table_insert(&(parser->global_table), function);
        if (result == -1) {
            parser_destroy(parser);
            exit(SEMANTIC_REDEFINITION_ERROR);
        }

        main_function->name = malloc(sizeof(char) * strlen(function->key) + 1);
        if (main_function->name == nullptr) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }
        strcpy(main_function->name, function->key);

        // {
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        main_function->body = parse_block(parser);
    }
    // setter parse : =
    else if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
             && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        // (
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
            || ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        // parse parameters //: TODO type check
        list_init(&(main_function->params), DLL_TYPE_TOKEN);
        parse_parameters(parser, main_function->params);
        // Setter have only one param
        if (main_function->params->count != 1) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        DataType *arg_types = malloc(sizeof(DataType) * main_function->params->count);
        char **arg_names = malloc(sizeof(char *) * main_function->params->count);
        list_first(main_function->params);
        int idx = 0;
        while (list_is_active(main_function->params)) {
            char *param = malloc(
                sizeof(char) * strlen(((TokenPtr) list_get_data(main_function->params))->Data.str_value) + 1);
            if (param == nullptr) {
                parser_destroy(parser);
                exit(INTERNAL_ERROR);
            }
            strcpy(param, ((TokenPtr) list_get_data(main_function->params))->Data.str_value);
            arg_names[idx] = param;
            arg_types[idx] = DT_NONE;
            list_next(main_function->params);
            idx++;
        }
        // )
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        // Check in symtable and add Setter if not declared yet
        char *concat_name = concat("set_", name);
        h_item *setter = hash_table_init_item
        (concat_name, true, T_FUN, DT_NONE, false,
         main_function->params->count, arg_names, arg_types);
        free(concat_name);
        concat_name = nullptr;
        int result = hash_table_insert(&(parser->global_table), setter);
        if (result == -1) {
            parser_destroy(parser);
            exit(SEMANTIC_REDEFINITION_ERROR);
        }

        main_function->name = malloc(sizeof(char) * strlen(setter->key) + 1);
        if (main_function->name == nullptr) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }
        strcpy(main_function->name, setter->key);

        // {
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        main_function->body = parse_block(parser);
    }
    // Getter parse : {
    else if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
             && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LBRACE) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        // Check in symtable and add Getter if not declared yet
        char *concat_name = concat("get_", name);
        h_item *getter = hash_table_init_item
        (concat_name, true, T_FUN, DT_NONE, false,
         0, nullptr, nullptr);
        free(concat_name);
        concat_name = nullptr;
        int result = hash_table_insert(&(parser->global_table), getter);
        if (result == -1) {
            parser_destroy(parser);
            exit(SEMANTIC_REDEFINITION_ERROR);
        }

        main_function->name = malloc(sizeof(char) * strlen(getter->key) + 1);
        if (main_function->name == nullptr) {
            parser_destroy(parser);
            exit(INTERNAL_ERROR);
        }
        strcpy(main_function->name, getter->key);

        main_function->body = parse_block(parser);
    } else {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    parser_save_local_variables(parser);
    list_delete_last(parser->local_tables_list);

    return main_function;
}

int parser_save_local_variables(ParserPtr parser) {
    list_last(parser->ast->functions);
    if (!list_is_active(parser->ast->functions)) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }
    FunctionPtr function = list_get_data(parser->ast->functions);

    list_last(parser->local_tables_list);
    if (!list_is_active(parser->local_tables_list)) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }
    hash_table *local_variables = list_get_data(parser->local_tables_list);

    for (size_t i = 0; i < local_variables->arr_size; i++) {
        if (local_variables->items[i] == nullptr) continue;

        h_item *item = hash_table_init_item(local_variables->items[i]->key, local_variables->items[i]->defined,
                                            local_variables->items[i]->i_type, local_variables->items[i]->d_type,
                                            local_variables->items[i]->is_float, 0,
                                            nullptr, nullptr);

        bool found = false;
        list_first(function->params);
        while (list_is_active(function->params)) {
            if (strcmp(((TokenPtr) list_get_data(function->params))->Data.str_value, item->key) == 0) {
                found = true;
                break;
            }
            list_next(function->params);
        }
        if (found) {
            hash_table_free_item(item);
            continue;
        }

        int result = hash_table_insert(&(function->local_variables), item);
        if (result == -1) {
            hash_table_free_item(item);
        }
    }

    return 0;
}

void *parse_statement(ParserPtr parser) {
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    StatementPtr statement = nullptr;

    if (((Token *) (parser->tokens->active->data))->type == TT_KEYWORD) {
        switch (((Token *) (parser->tokens->active->data))->Data.keyword) {
            case KT_IF:

                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }
                statement = statement_init(ST_COND_IF);
                statement->data = parse_if_statement(parser);

                break;
            case KT_WHILE:

                // create local scope
                list_append(parser->local_tables_list, hash_table_init(10));

                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }
                statement = statement_init(ST_LOOP_WHILE);
                statement->data = parse_while_statement(parser);

                // delete local scope
                parser_save_local_variables(parser);
                list_delete_last(parser->local_tables_list);

                break;
            case KT_VAR:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }
                statement = statement_init(ST_VAR_DECL);
                statement->data = parse_variable_declaration(parser);
                break;
            case KT_RETURN:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }
                statement = statement_init(ST_RETURN);
                statement->data = parse_return_statement(parser);
                break;
            /*case KT_BREAK:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) parser_destroy(parser); exit(SYNTAX_ERROR);
                parse_break_statement(parser);
                break;*/
            case KT_IFJ:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }
                //parse_ifj_function(parser);
                break;

            default:
                parser_destroy(parser);
                exit(SEMANTIC_OTHER_ERROR);
                break;
        }
    } else if (((Token *) (parser->tokens->active->data))->type == TT_ID) {
        statement = statement_init(ST_ASSIGN);
        statement->data = parse_variable_definition(parser, nullptr);
    }
    // For Block "{...}" statement
    else if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL && ((Token *) (parser->tokens->active->
                 data))->Data.symbol == ST_LBRACE) {
        // create local scope
        list_append(parser->local_tables_list, hash_table_init(10));

        // skip : {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        statement = statement_init(ST_BLOCK);
        statement->data = parse_block_statement(parser);

        // delete local scope
        parser_save_local_variables(parser);
        list_delete_last(parser->local_tables_list);
    } else {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    return statement;
}

BlockStatementPtr parse_block_statement(ParserPtr parser) {
    BlockStatementPtr block_statement = malloc(sizeof(BlockStatement));
    if (block_statement == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    block_statement->statements = parse_block(parser);

    return block_statement;
}


AssignStatementPtr parse_variable_definition(ParserPtr parser, h_item *variable) {
    // after declaration

    AssignStatementPtr assign = malloc(sizeof(AssignStatement));
    if (assign == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    if (variable != nullptr) {
        assign->var_name = malloc(sizeof(char) * strlen(variable->key) + 1);
        strcpy(assign->var_name, variable->key);

        // must be : =
        if (((Token *) (parser->tokens->active->data))->type != TT_OPERATOR
            || ((Token *) (parser->tokens->active->data))->Data.operator_type != OT_ASSIGN) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }
        // skip : =
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) {
            parser_destroy(parser);
            exit(SYNTAX_ERROR);
        }

        auto code = parse_expression(parser, &assign->value);
        if (code != 0) {
            parser_destroy(parser);
            exit(code);
        }

        return assign;
    }

    // define variable without declaration
    if (((Token *) (parser->tokens->active->data))->type == TT_ID) {
        // identifier
        char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;

        // global variable
        char *first_presence = strstr(name, "__");
        if (first_presence != nullptr && first_presence - name == 0) {
            variable = hash_table_find(parser->global_table, name, 0);
            if (variable == nullptr) {
                variable = hash_table_init_item(name, true, T_VAR, DT_NONE,
                                                false, 0, nullptr, nullptr);
                int result = hash_table_insert(&(parser->global_table), variable);
                if (result == -1) {
                    hash_table_free_item(variable);
                }
                variable = hash_table_init_item(name, true, T_VAR, DT_NONE,
                                                false, 0, nullptr, nullptr);
                result = hash_table_insert(&(parser->ast->global_variables), variable);
                if (result == -1) {
                    hash_table_free_item(variable);
                }
            }

            assign->var_name = malloc(sizeof(char) * strlen(variable->key) + 1);
            strcpy(assign->var_name, variable->key);

            // skip id
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }
            // must be : =
            if (((Token *) (parser->tokens->active->data))->type != TT_OPERATOR
                || ((Token *) (parser->tokens->active->data))->Data.operator_type != OT_ASSIGN) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }
            // skip : =
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }

            auto code = parse_expression(parser, &assign->value);
            if (code != 0) {
                parser_destroy(parser);
                exit(code);
            }

            return assign;
        }
        // local variable
        else {
            // Save current list position
            void *saved_active = parser->local_tables_list->active;

            char *saved_variable = nullptr;
            int current_scope = parser->local_tables_list->count;

            list_last(parser->local_tables_list);
            while (list_is_active(parser->local_tables_list) && variable == nullptr) {
                saved_variable = name_scope(parser, name, current_scope);
                variable = hash_table_find(parser->local_tables_list->active->data, saved_variable, 0);

                current_scope--;
                list_prev(parser->local_tables_list);
                free(saved_variable);
                saved_variable = nullptr;
            }


            // no variable in local variables lists to define
            if (variable == nullptr) {
                // for setter check

                char *concat_name = concat("set_", name);
                h_item *setter = hash_table_init_item(concat_name, false, T_FUN,
                                                      DT_NONE, false,
                                                      1, nullptr, nullptr);

                int result = hash_table_insert(&(parser->global_table), setter);
                if (result < -1) {
                    parser_destroy(parser);
                    exit(INTERNAL_ERROR);
                }
                setter = hash_table_init_item(concat_name, false, T_FUN,
                                              DT_NONE, false,
                                              1, nullptr, nullptr);

                free(concat_name);
                concat_name = nullptr;

                char *global_setter = "!set";
                assign->var_name = strdup(global_setter);

                ExpressionTreePtr assign_expression_tree = expression_tree_init(FUNCALL);
                list_init(&(assign_expression_tree->expected_outcome), DLL_TYPE_INT);

                FunctionCallPtr function_call = malloc(sizeof(FunctionCall));
                function_call->function_name = strdup(setter->key);
                if (function_call->function_name == nullptr) {
                    parser_destroy(parser);
                    exit(INTERNAL_ERROR);
                }

                assign_expression_tree->data.function_ptr = function_call;

                function_call->arguments = nullptr;
                list_init(&(function_call->arguments), DLL_TYPE_EXPRESSION_TREE);

                // skip id
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }

                // must be : =
                if (((Token *) (parser->tokens->active->data))->type != TT_OPERATOR
                    || ((Token *) (parser->tokens->active->data))->Data.operator_type != OT_ASSIGN) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                    }
                // skip : =
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) {
                    parser_destroy(parser);
                    exit(SYNTAX_ERROR);
                }

                ExpressionTreePtr args = nullptr;
                auto code = parse_expression(parser, &args);
                if (code != 0) {
                    parser_destroy(parser);
                    exit(code);
                }

                list_append(function_call->arguments, args);

                assign->value = assign_expression_tree;

                return assign;
            }

            assign->var_name = malloc(sizeof(char) * strlen(variable->key) + 1);
            strcpy(assign->var_name, variable->key);

            // Restore list position
            parser->local_tables_list->active = saved_active;

            // skip id
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }
            // must be : =
            if (((Token *) (parser->tokens->active->data))->type != TT_OPERATOR
                || ((Token *) (parser->tokens->active->data))->Data.operator_type != OT_ASSIGN) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }
            // skip : =
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) {
                parser_destroy(parser);
                exit(SYNTAX_ERROR);
            }

            auto code = parse_expression(parser, &assign->value);
            if (code != 0) {
                parser_destroy(parser);
                exit(code);
            }

            return assign;
        }
    }

    parser_destroy(parser);
    exit(SEMANTIC_UNDEFINED_ERROR);
}

AssignStatementPtr parse_variable_declaration(ParserPtr parser) {
    // identifier
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;

    // can not declare global variable with VAR
    char *first_presence = strstr(name, "__");
    if (first_presence != nullptr && first_presence - name == 0) {
        parser_destroy(parser);
        exit(SEMANTIC_OTHER_ERROR);
    }

    AssignStatementPtr assign = malloc(sizeof(AssignStatement));
    if (assign == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    // local variable
    char *new_name = name_scope(parser, name, parser->local_tables_list->count);

    h_item *variable = nullptr;

    list_last(parser->local_tables_list);
    variable = hash_table_find(parser->local_tables_list->active->data, new_name, 0);

    // can not declare variable with same name
    if (variable != nullptr) {
        parser_destroy(parser);
        exit(SEMANTIC_REDEFINITION_ERROR);
    }
    variable = hash_table_init_item(new_name, true, T_VAR, DT_NONE,
                                    false, 0, nullptr, nullptr);

    list_last(parser->local_tables_list);
    hash_table **table = malloc(sizeof(hash_table *));
    *table = list_get_data(parser->local_tables_list);
    int result = hash_table_insert(table, variable);
    list_set_data(parser->local_tables_list, *table);
    if (result == -1) {
        parser_destroy(parser);
        exit(SEMANTIC_UNDEFINED_ERROR);
    } else if (result < -1) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    free(table);
    table = nullptr;

    assign->var_name = malloc(sizeof(char) * strlen(new_name) + 1);
    strcpy(assign->var_name, new_name);
    assign->value = nullptr;

    free(new_name);
    new_name = nullptr;

    // check for the definition : =
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
        && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN
    ) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    return assign;
}

IfStatementPtr parse_if_statement(ParserPtr parser) {
    IfStatementPtr if_statement = malloc(sizeof(IfStatement));
    if (if_statement == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }


    // create local scope
    list_append(parser->local_tables_list, hash_table_init(10));

    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        || ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // parse condition
    auto code = parse_expression(parser, &if_statement->condition);
    if (code != 0) {
        parser_destroy(parser);
        exit(code);
    }

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        || ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // {
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    if_statement->statements = parse_block(parser);

    // delete local scope
    parser_save_local_variables(parser);
    list_delete_last(parser->local_tables_list);


    // create local scope
    list_append(parser->local_tables_list, hash_table_init(10));

    // else
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD
        || ((Token *) (parser->tokens->active->data))->Data.keyword != KT_ELSE) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    // {
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    if_statement->else_statements = parse_block(parser);

    // delete local scope
    parser_save_local_variables(parser);
    list_delete_last(parser->local_tables_list);


    return if_statement;
}

WhileStatementPtr parse_while_statement(ParserPtr parser) {
    WhileStatementPtr while_statement = malloc(sizeof(WhileStatement));
    if (while_statement == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        || ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // parse condition
    auto code = parse_expression(parser, &while_statement->condition);
    if (code != 0) {
        parser_destroy(parser);
        exit(code);
    }

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        || ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    // {
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL || ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) {
        parser_destroy(parser);
        exit(SYNTAX_ERROR);
    }

    while_statement->statements = parse_block(parser);
    return while_statement;
}

ReturnStatementPtr parse_return_statement(ParserPtr parser) {
    ReturnStatementPtr return_statement = malloc(sizeof(ReturnStatement));
    if (return_statement == nullptr) {
        parser_destroy(parser);
        exit(INTERNAL_ERROR);
    }

    auto code = parse_expression(parser, &return_statement->value);
    if (code != 0) {
        parser_destroy(parser);
        exit(code);
    }

    return return_statement;
}

int parse_break_statement(ParserPtr parser) {
    // placeholder
    if (parser == nullptr) {
    }
    return 0;
}

// --- End declare functions
