/*Parser

author Oleksandr Bondar*/

#include "parser.h"
#include "precedence_analysis.h"

// --- Define functions ---

int parse_prolog(ParserPtr parser);

int parse_class_body(ParserPtr parser);

int parse_function_definition(ParserPtr parser);

int parse_variable_definition(ParserPtr parser);

int parse_if_statement(ParserPtr parser);

int parse_while_statement(ParserPtr parser);

int parse_return_statement(ParserPtr parser);

int parse_break_statement(ParserPtr parser);

//: TODO how is token after dot is look like
int parse_ifj_function(ParserPtr parser);

//: TODO add only if global variable can be define out of function block
// int pase_global_variable(ParserPtr parser);

int parse_function_call(ParserPtr parser);

int parse_statement(ParserPtr parser);

int parse_block(ParserPtr parser);

int parse_variable_declaration(ParserPtr parser);

// --- End define functions ---

ParserPtr init_parser(ListPtr tokens) {
    ParserPtr parser = (ParserPtr) malloc(sizeof(Parser));
    if (parser == nullptr)
        exit(INTERNAL_ERROR);

    parser->tokens = tokens;
    parser->ast = init_ast();
    parser->global_table = hash_table_init(100);
    list_init(&(parser->local_tables_list), DLL_TYPE_TABLE);

    return parser;
}

void parser_destroy(ParserPtr parser) {
    if (parser == nullptr) return;

    int result = hash_table_free(parser->global_table);
    if (result != 1) exit(INTERNAL_ERROR);

    list_free(parser->local_tables_list);
    destroy_ast(parser->ast);
    list_free(parser->tokens);

    free(parser);
}

// --- Declare functions

int parse_block(ParserPtr parser) {
    // while for parsing code
    if (parser->tokens->active == nullptr) exit(1);
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RBRACE) {
        int result = parse_statement(parser);
        if (result != 0) exit(1);
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);
    }

    // skip : }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    return 0;
}

int parse_program(ParserPtr parser) {
    int result;

    result = parse_prolog(parser);
    if (result != 0) return result;

    result = parse_class_body(parser);
    if (result != 0) {
        parser_destroy(parser);
        return result;
    }

    if (hash_table_find(parser->global_table, "main", 0) == nullptr) {
        parser_destroy(parser);
        return 3;
    }

    return 0;
}

int parse_prolog(ParserPtr parser) {
    // import
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IMPORT) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // "ifj25"
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_ID && strcmp(((Token *) (parser->tokens->active->data))->
                                                                            Data.str_value, "ifj25") != 0) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // for
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_FOR) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // Ifj
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_ID && strcmp(((Token *) (parser->tokens->active->data))->
                                                                            Data.str_value, "Ifj") != 0) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    return 0;
}

int parse_class_body(ParserPtr parser) {
    // class
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_CLASS) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // Program
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // {
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))->
        Data.symbol != ST_LBRACE) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // main while for parsing functions
    if (parser->tokens->active == nullptr) exit(1);
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))->
           Data.symbol != ST_RBRACE) {
        // static for every function
        if (parser->tokens->active == nullptr) exit(1);
        if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))
            ->
            Data.keyword != KT_STATIC) {
            exit(1);
        } //: TODO global variable out of function?
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        parse_function_definition(parser);
    }

    // }
    list_next(parser->tokens);
    // nothing can be out of class
    if (parser->tokens->active != nullptr) exit(1);

    return 0;
}

int parse_function_definition(ParserPtr parser) {
    // identefikator
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        exit(1);
    }
    char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    list_append(parser->local_tables_list, hash_table_init(10));

    if (parser->tokens->active == nullptr) exit(1);
    // function parse : (
    if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LPAREN) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        //: TODO parse params
        int argc = 0;
        char **arg_names = nullptr;
        DataType *arg_types = nullptr;

        // )
        if (parser->tokens->active == nullptr) exit(1);
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            exit(1);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        // Check in symtable and add Function if not declared yet
        h_item *function = hash_table_init_item
                (name, true, T_FUN, DT_NONE, false, argc, arg_names, arg_types);
        int result = hash_table_insert(&(parser->global_table), function);
        if (result == -1) { exit(1); }

        // {
        if (parser->tokens->active == nullptr) exit(1);
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            exit(1);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        parse_block(parser);
    }
    // setter parse : =
    else if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
             && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        //: TODO parse param (only one param)
        int argc = 1; // setter have always 1 parameter
        char **arg_names = nullptr;
        DataType *arg_types = nullptr;

        // )
        if (parser->tokens->active == nullptr) exit(1);
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            exit(1);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        // Check in symtable and add Setter if not declared yet
        h_item *setter = hash_table_init_item
                (name, true, T_SETTER, DT_NONE, false, argc, arg_names, arg_types);
        int result = hash_table_insert(&(parser->global_table), setter);
        if (result == -1) { exit(1); }

        // {
        if (parser->tokens->active == nullptr) exit(1);
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            exit(1);
        }
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        parse_block(parser);
    }
    // Getter parse : {
    else if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
             && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LBRACE) {
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) exit(1);

        // Check in symtable and add Setter if not declared yet
        h_item *getter = hash_table_init_item
                (name, true, T_GETTER, DT_NONE, false, 0, nullptr, nullptr);
        int result = hash_table_insert(&(parser->global_table), getter);
        if (result == -1) { exit(1); }

        parse_block(parser);
    } else { exit(1); }

    list_delete_last(parser->local_tables_list);

    return 0;
}

int parse_statement(ParserPtr parser) {
    if (parser->tokens->active == nullptr) exit(1);

    if (((Token *) (parser->tokens->active->data))->type == TT_KEYWORD) {
        switch (((Token *) (parser->tokens->active->data))->Data.keyword) {
            case KT_IF:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_if_statement(parser);
                break;
            case KT_WHILE:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_while_statement(parser);
                break;
            case KT_VAR:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_variable_definition(parser);
                break;
            case KT_RETURN:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_return_statement(parser);
                break;
            /*case KT_BREAK:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_break_statement(parser);
                break;*/
            case KT_IFJ:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) exit(1);
                parse_ifj_function(parser);
                break;

            default:
                // exit(1);
                break;
        }
    } else if (((Token *) (parser->tokens->active->data))->type == TT_ID) {
        parse_variable_declaration(parser);
    } else {
        exit(1);
    }

    return 0;
}

int parse_variable_declaration(ParserPtr parser) {
    // identificator
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) { exit(1); }

    char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;

    // if global variable, check if its in symtable and add if not
    if (strstr(name, "__") != nullptr) {
        h_item *variable = hash_table_find(parser->global_table, name, 0);
        if (variable == nullptr) {
            variable = hash_table_init_item(name, true, T_VAR, DT_NONE,
                                            false, 0, nullptr, nullptr);
            hash_table_insert(&(parser->global_table), variable);
        } else {
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) exit(1);

            // check for the declaration
            if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
                && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
                parse_expression(parser); //: TODO
            }
        }
    }
    // local variable declaration
    else {
        h_item *variable = nullptr;
        list_last(parser->local_tables_list);
        while (list_is_active(parser->local_tables_list) && variable == nullptr) {
            variable = hash_table_find(parser->local_tables_list->active->data, name, 0);
            list_next(parser->local_tables_list);
        }
        if (variable == nullptr) {
            // have to be defined before decalration
            exit(1);
        }
        // check for the declaration
        if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
            && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
            parse_expression(parser); //: TODO
        } else { exit(1); }
    }

    return 0;
}

int parse_variable_definition(ParserPtr parser) {
    // identificator
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) { exit(1); }

    char *name = ((Token *) (parser->tokens->active->data))->Data.str_value;

    // check if variable is global / local and if it's in the symtable
    if (strstr(name, "__") != nullptr) {
        // cant be var before global variable
        exit(1);
    }

    // local variable
    h_item *variable = nullptr;
    list_last(parser->local_tables_list);
    while (list_is_active(parser->local_tables_list) && variable == nullptr) {
        variable = hash_table_find(parser->local_tables_list->active->data, name, 0);
        list_next(parser->local_tables_list);
    }
    if (variable != nullptr) {
        exit(1);
    }

    // check for the declaration
    if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
        && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
        parse_expression(parser); //: TODO
    }

    variable = hash_table_init_item(name, true, T_VAR, DT_NONE,
                                    false, 0, nullptr, nullptr);

    list_last(parser->local_tables_list);
    int result = hash_table_insert(list_get_data(parser->local_tables_list), variable);
    if (result < 0) {
        exit(1);
    }

    return 0;
}

int parse_if_statement(ParserPtr parser) {
    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    //: TODO parse conditions

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // {
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    parse_block(parser);

    // else
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD
        && ((Token *) (parser->tokens->active->data))->Data.keyword != KT_ELSE) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);
    // {
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    parse_block(parser);

    return 0;
}

int parse_while_statement(ParserPtr parser) {
    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    //: TODO parse conditions

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    // {
    if (parser->tokens->active == nullptr) exit(1);
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        exit(1);
    }
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    parse_block(parser);
    return 0;
}

int parse_return_statement(ParserPtr parser) {
    parse_expression(parser); //: TODO
    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) exit(1);

    return 0;
}

int parse_break_statement(ParserPtr parser) {
    // placeholder
    if (parser == nullptr) {
    }
    return 0;
}

int parse_function_call(ParserPtr parser) {
    // placeholder
    if (parser == nullptr) {
    }
    return 0;
}

int parse_ifj_function(ParserPtr parser) {
    //placeholder
    if (parser == nullptr) {
    }
    return 0;
}

// --- End declare functions
