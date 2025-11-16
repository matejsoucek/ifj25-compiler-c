/*Parser

author Oleksandr Bondar*/

#include "parser.h"
#include "precedence_analysis.h"

// --- Define functions ---

int parse_program(ListPtr tokens, ASTPtr ast);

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

// --- End define functions ---

ParserPtr init_parser(ListPtr tokens, ASTPtr ast) {
    ParserPtr parser = (ParserPtr) malloc(sizeof(Parser));
    if (parser == nullptr)
        exit(INTERNAL_ERROR);

    parser->tokens = tokens;
    parser->ast = ast;
    parser->global_table = hash_table_init(100);
    list_init(&(parser->local_tables_list), DLL_TYPE_TABLE);

    return parser;
}

void parser_destroy(ParserPtr parser) {
    if (parser == nullptr) return;

    int result = hash_table_free(parser->global_table);
    if (result != 1) exit(INTERNAL_ERROR);

    list_free(parser->local_tables_list);
    destroj_ast(parser->ast);
    list_free(parser->tokens);

    free(parser);
}

// --- Declare functions

int parse_program(ListPtr tokens, ASTPtr ast) {
    ParserPtr parser = init_parser(tokens, ast);

    int result;

    result = parse_prolog(parser);
    if (result != 0) return result;

    result = parse_class_body(parser);
    if (result != 0) {
        parser_destroy(parser);
        return result;
    }

    if (hash_table_find(parser->global_table, "main") == nullptr) {
        parser_destroy(parser);
        return 3;
    }

    parser_destroy(parser);

    return 0;
}

int parse_prolog(ParserPtr parser) {
    // import
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IMPORT) {
        return 1;
    }
    list_next(parser->tokens);

    // "ifj25"
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_ID && strcmp(((Token *) (parser->tokens->active->data))->
                                                                            Data.str_value, "ifj25") != 0) {
        return 1;
    }
    list_next(parser->tokens);

    // for
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IMPORT) {
        return 1;
    }
    list_next(parser->tokens);

    // Ifj
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_ID && strcmp(((Token *) (parser->tokens->active->data))->
                                                                            Data.str_value, "Ifj") != 0) {
        return 1;
    }
    list_next(parser->tokens);

    return 0;
}

int parse_class_body(ParserPtr parser) {
    // class
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))->
        Data.keyword != KT_IMPORT) {
        return 1;
    }
    list_next(parser->tokens);

    // Program
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        return 1;
    }
    list_next(parser->tokens);

    // {
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))->
        Data.symbol != ST_LBRACE) {
        return 1;
    }
    list_next(parser->tokens);

    // main while for parsing functions
    if (parser->tokens->active == nullptr) return 1;
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))->
           Data.symbol != ST_RBRACE) {
        // static for every function
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD && ((Token *) (parser->tokens->active->data))
            ->
            Data.keyword != KT_STATIC) {
            return 1;
        } //: TODO global variable out of function?
        list_next(parser->tokens);

        parse_function_definition(parser);
    }

    return 0;
}

int parse_function_definition(ParserPtr parser) {
    // identefikator
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_ID) {
        return 1;
    }
    list_next(parser->tokens);

    if (parser->tokens->active == nullptr) return 1;
    // function parse : (
    if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LPAREN) {
        list_next(parser->tokens);

        //: TODO parse params

        // )
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            return 1;
        }
        list_next(parser->tokens);

        // {
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            return 1;
        }
        list_next(parser->tokens);

        // while for parsing code
        if (parser->tokens->active == nullptr) return 1;
        while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
                   data))->
               Data.symbol != ST_RBRACE) {
            parse_statement(parser);
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) return 1;
        }
    }
    // setter parse : =
    else if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
             && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
        list_next(parser->tokens);

        //: TODO parse param (only one param)

        // )
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_RPAREN) {
            return 1;
        }
        list_next(parser->tokens);

        // {
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            return 1;
        }
        list_next(parser->tokens);

        // while for parsing code
        if (parser->tokens->active == nullptr) return 1;
        while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
                   data))->
               Data.symbol != ST_RBRACE) {
            parse_statement(parser);
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) return 1;
        }
    }
    // Getter parse : {
    else if (((Token *) (parser->tokens->active->data))->type == TT_SYMBOL
             && ((Token *) (parser->tokens->active->data))->Data.symbol == ST_LPAREN) {
        list_next(parser->tokens);

        // {
        if (parser->tokens->active == nullptr) return 1;
        if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
            ->
            Data.symbol != ST_LBRACE) {
            return 1;
        }
        list_next(parser->tokens);

        // while for parsing code
        if (parser->tokens->active == nullptr) return 1;
        while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
                   data))->
               Data.symbol != ST_RBRACE) {
            parse_statement(parser);
            list_next(parser->tokens);
            if (parser->tokens->active == nullptr) return 1;
        }
    } else { return 1; }


    return 0;
}

int parse_statement(ParserPtr parser) {
    if (parser->tokens->active == nullptr) return 1;

    if (((Token *) (parser->tokens->active->data))->type == TT_KEYWORD) {
        switch (((Token *) (parser->tokens->active->data))->Data.keyword) {
            case KT_IF:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_if_statement(parser);
                break;
            case KT_WHILE:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_while_statement(parser);
                break;
            case KT_VAR:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_variable_definition(parser);
                break;
            case KT_RETURN:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_return_statement(parser);
                break;
            case KT_BREAK:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_break_statement(parser);
                break;
            case KT_IFJ:
                list_next(parser->tokens);
                if (parser->tokens->active == nullptr) return 1;
                parse_ifj_function(parser);
                break;

            default:
                // return 1;
                break;
        }
    }

    return 0;
}

int parse_variable_definition(ParserPtr parser) {
    // identification
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL) { return 1; }

    list_next(parser->tokens);
    if (parser->tokens->active == nullptr) return 1;

    // check for the declaration
    if (((Token *) (parser->tokens->active->data))->type == TT_OPERATOR
        && ((Token *) (parser->tokens->active->data))->Data.operator_type == OT_ASSIGN) {
        parse_expression(parser);
    }

    return 0;
}

int parse_if_statement(ParserPtr parser) {
    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        return 1;
    }
    list_next(parser->tokens);

    //: TODO parse conditions

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        return 1;
    }
    list_next(parser->tokens);

    // {
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        return 1;
    }
    list_next(parser->tokens);

    // while for parsing code
    if (parser->tokens->active == nullptr) return 1;
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RBRACE) {
        parse_statement(parser);
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) return 1;
    }

    // else
    if (((Token *) (parser->tokens->active->data))->type != TT_KEYWORD
        && ((Token *) (parser->tokens->active->data))->Data.keyword != KT_VAR) {
        return 1;
    }
    list_next(parser->tokens);
    // {
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        return 1;
    }
    list_next(parser->tokens);

    // while for parsing code
    if (parser->tokens->active == nullptr) return 1;
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RBRACE) {
        parse_statement(parser);
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) return 1;
    }

    return 0;;
}

int parse_while_statement(ParserPtr parser) {
    // (
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_LPAREN) {
        return 1;
    }
    list_next(parser->tokens);

    //: TODO parse conditions

    // )
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL
        && ((Token *) (parser->tokens->active->data))->Data.symbol != ST_RPAREN) {
        return 1;
    }
    list_next(parser->tokens);

    // {
    if (parser->tokens->active == nullptr) return 1;
    if (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->data))
        ->
        Data.symbol != ST_LBRACE) {
        return 1;
    }
    list_next(parser->tokens);

    // while for parsing code
    if (parser->tokens->active == nullptr) return 1;
    while (((Token *) (parser->tokens->active->data))->type != TT_SYMBOL && ((Token *) (parser->tokens->active->
               data))->
           Data.symbol != ST_RBRACE) {
        parse_statement(parser);
        list_next(parser->tokens);
        if (parser->tokens->active == nullptr) return 1;
    }
    return 0;;
}

int parse_return_statement(ParserPtr parser) {
    parse_expression(parser);
    list_next(parser->tokens);

    return 0;
}

int parse_break_statement(ParserPtr parser) {
    // placeholder
    if (parser == nullptr) {
    }
    return 0;;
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
