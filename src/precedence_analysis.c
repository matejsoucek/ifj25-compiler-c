//
// Created by filipv on 27.10.25.
//

#include "precedence_analysis.h"
#include <string.h>

#include "error_codes.h"
#include "parser.h"
#include "token.h"
#include "parser-token.h"

/* --- parsing config --- */

bool g_perform_expression_optimizations = false;
bool g_perform_semantic_checks = true;
bool g_expression_var_defined_check = true;

static const char *buildin_ids[] = {
    "read_str",
    "read_num",
    "write",
    "floor",
    "str",
    "length",
    "substring",
    "strcmp",
    "ord",
    "chr"
};
static constexpr int buildin_count = sizeof(buildin_ids) / sizeof(buildin_ids[0]);

/* --- precedence table --- */

static const TableRelations PRECEDENCE_TABLE[9][9] = {
    //    */         +-        REL       IS        EQ        (         )         $         i
    {TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN}, // */
    {TR_OPEN, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN}, // +-
    {TR_OPEN, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN}, // REL
    {TR_OPEN, TR_OPEN, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN}, // IS
    {TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_CLOSE, TR_OPEN, TR_CLOSE, TR_CLOSE, TR_OPEN}, // EQ
    {TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_EQUAL, TR_EMPTY, TR_OPEN}, // (
    {TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_EMPTY, TR_CLOSE, TR_CLOSE, TR_EMPTY}, // )
    {TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_OPEN, TR_EMPTY, TR_ACCEPT, TR_OPEN}, // $
    {TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_EMPTY, TR_CLOSE, TR_CLOSE, TR_EMPTY}, // i
};

/* --- helper functions --- */

static int token_to_table_index(TokenPtr token) {
    if (token == nullptr) return IDX_DOLLAR;

    switch (token->type) {
        // valid keywords are: "is", "Null", "String" and "Num"
        case TT_KEYWORD:
            switch (token->Data.keyword) {
                case KT_NULLTYPE:
                case KT_NULL:
                case KT_STRING:
                case KT_NUM:
                    return IDX_ID;
                default:
                    return IDX_DOLLAR;
            }

        // symbol can be either '(' or ')'
        case TT_SYMBOL:
            switch (token->Data.symbol) {
                case ST_LPAREN: return IDX_LPAREN;
                case ST_RPAREN: return IDX_RPAREN;
                default: return IDX_DOLLAR;
            }

        // identifiers and literals (terminals)
        case TT_ID:
        case TT_FLOAT_LITERAL:
        case TT_INT_LITERAL:
        case TT_STRING_LITERAL:
            return IDX_ID;

        case TT_OPERATOR:
            switch (token->Data.operator_type) {
                case OT_MULTIPLY:
                case OT_DIVIDE:
                    return IDX_MUL_DIV;
                case OT_PLUS:
                case OT_MINUS:
                    return IDX_PLUS_MINUS;
                case OT_LESS:
                case OT_LESS_EQUAL:
                case OT_GREATER:
                case OT_GREATER_EQUAL:
                    return IDX_REL;
                case OT_IS:
                    return IDX_IS;
                case OT_EQUAL:
                case OT_NOT_EQUAL:
                    return IDX_EQ;
                default:
                    return IDX_DOLLAR;
            }

        default:
            return IDX_DOLLAR;
    }
}

static int find_last_handle(ListPtr stack, ParserTokenPtr *handle) {
    if (stack->count < 3) return INTERNAL_ERROR; // Should not happen if logic is correct

    // cycle until a handle is found
    list_last(stack);
    while (list_is_active(stack)) {
        if (((ParserTokenPtr) stack->active->data)->type == STACK_ITEM_HANDLE) break;
        list_prev(stack);
    }

    *handle = stack->active->data;
    if (*handle == nullptr)
        return SYNTAX_ERROR; // Missing handle means syntax error
    return OPERATION_OK;
}

/**
 * @brief Moves a sequence of items from the source list to the destination list, starting from the specified handle.
 * @param source The list from which items are to be moved.
 * @param dest The list to which items are to be moved.
 * @param start The parser token marking the start of the handle to move.
 * @return Returns 0 on success, or a non-zero value on failure.
 */
static int move_to_temp_list(ListPtr source, ListPtr dest, ParserTokenPtr start) {
    // move to the start of the handle
    list_last(source);

    // add temp element
    list_append(dest, parser_token_init_bottom());
    list_last(dest);

    while (list_is_active(source)) {
        if (source->active->data == start) {
            // remove the handle
            list_delete_last(source);
            break;
        }

        // add the item to the destination list
        list_insert_before(dest, source->active->data);
        list_prev(dest);
        source->active->data = nullptr;

        // remove the item from the source list and move
        list_prev(source);
        list_delete_after(source);
    }

    // remove temp element
    list_delete_last(dest);
    return OPERATION_OK;
}

/**
 * @brief Searches the first item that is a TERMINAL or the BOTTOM from the end of the list
 * @param stack the precedence parser stack.
 * @return a pointer to the top-most terminal or bottom item.
 */
static ParserTokenPtr find_top_terminal(ListPtr stack) {
    list_last(stack);
    while (list_is_active(stack)) {
        ParserTokenPtr item = list_get_data(stack);
        if (item->type == STACK_ITEM_TERMINAL || item->type == STACK_ITEM_BOTTOM) {
            return item;
        }

        // if item was a non-terminal or handle (<), go back
        list_prev(stack);
    }
    return nullptr;
}

static int optimize_tree(ExpressionTreePtr tree) {
    (void) tree; // TODO
    return OPERATION_OK;
}

static int get_builtin_id(const char *input) {
    for (int i = 0; i < buildin_count; i++) {
        if (strcmp(input, buildin_ids[i]) == 0) {
            return i; // found - return the index (0-9)
        }
    }
    return -1; // not found
}

static int parse_function_args(ParserPtr parser, ListPtr args) {
    TokenPtr current_token = (TokenPtr) parser->tokens->active->data;
    TokenType current_type = current_token->type;
    list_prev(parser->tokens);
    do {
        list_next(parser->tokens);
        ExpressionTreePtr tree;
        auto code = parse_expression(parser, &tree);
        if (code != OPERATION_OK) return code;
        if (tree == nullptr) return SEMANTIC_OTHER_ERROR;
        list_append(args, tree);
        current_token = (TokenPtr) parser->tokens->active->data;
        current_type = current_token->type;
    } while (current_type == TT_SYMBOL && current_token->Data.symbol == ST_COMMA);
    return OPERATION_OK;
}

static int parse_funcall(ParserPtr parser, FunctionCallPtr out_fun_call) {
    TokenPtr current_token = parser->tokens->active->data;
    if (current_token->type != TT_ID) return SYNTAX_ERROR;

    out_fun_call->function_name = current_token->Data.str_value;
    current_token->Data.str_value = nullptr;
    list_next(parser->tokens);
    list_next(parser->tokens);

    list_init(&out_fun_call->arguments, DLL_TYPE_EXPRESSION_TREE);
    if (!(((TokenPtr) parser->tokens->active->data)->type == TT_SYMBOL
          && ((TokenPtr) parser->tokens->active->data)->Data.symbol == ST_RPAREN)) {
        int code = parse_function_args(parser, out_fun_call->arguments);
        if (code != OPERATION_OK) return code;
    }

    current_token = parser->tokens->active->data;
    if (!(current_token->type == TT_SYMBOL && ((TokenPtr) parser->tokens->active->data)->Data.symbol == ST_RPAREN))
        return SYNTAX_ERROR;

    list_next(parser->tokens);
    return OPERATION_OK;
}

static bool is_number_or_variable(ExpressionTreePtr tree) {
    return expression_tree_contains_expected_outcome(tree, NUMBER_INT)
           || expression_tree_contains_expected_outcome(tree, NUMBER_FLOAT)
           || expression_tree_contains_expected_outcome(tree, VARIABLE);
}

/* --- primary functions --- */

int check_tree_semantics(ExpressionTreePtr tree) {
    if (tree == nullptr) return INTERNAL_ERROR;
    if (tree->left == nullptr || tree->right == nullptr) return INTERNAL_ERROR;

    // for this tree to be a constant, both sub-trees must be constants
    tree->is_constant = tree->left->is_constant && tree->right->is_constant;

    switch (tree->data.operator_type) {
        case OT_PLUS: {
            bool are_both_variables =
                    expression_tree_contains_expected_outcome(tree->left, VARIABLE)
                    && expression_tree_contains_expected_outcome(tree->right, VARIABLE);

            if (are_both_variables) {
                expression_tree_set_expected_outcome(tree, NUMBER_FLOAT);
                expression_tree_add_expected_outcome(tree, NUMBER_INT);
                expression_tree_add_expected_outcome(tree, STRING);
                break;
            }

            bool is_left_string_or_var =
                    expression_tree_contains_expected_outcome(tree->left, STRING)
                    || expression_tree_contains_expected_outcome(tree->left, VARIABLE);

            bool is_right_string_or_var =
                    expression_tree_contains_expected_outcome(tree->right, STRING)
                    || expression_tree_contains_expected_outcome(tree->right, VARIABLE);

            // check if this is string concatenation
            if (is_left_string_or_var && is_right_string_or_var) {
                expression_tree_set_expected_outcome(tree, STRING);
                break;
            }

            // check if both sub trees are expected to be numbers
            bool is_left_number_or_var = is_number_or_variable(tree->left);
            bool is_right_number_or_var = is_number_or_variable(tree->right);

            if (is_left_number_or_var && is_right_number_or_var) {
                expression_tree_set_expected_outcome(tree, NUMBER_INT);
                if (expression_tree_is_expected_outcome(tree->left, NUMBER_INT) && expression_tree_is_expected_outcome(
                        tree->right, NUMBER_INT))
                    break;
                expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
                break;
            }

            return SEMANTIC_TYPE_ERROR;
        }

        case OT_MINUS: {
            bool is_left_number_or_var = is_number_or_variable(tree->left);
            bool is_right_number_or_var = is_number_or_variable(tree->right);

            if (is_left_number_or_var && is_right_number_or_var) {
                expression_tree_set_expected_outcome(tree, NUMBER_INT);
                if (expression_tree_is_expected_outcome(tree->left, NUMBER_INT) && expression_tree_is_expected_outcome(
                        tree->right, NUMBER_INT))
                    break;
                expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
                break;
            }

            return SEMANTIC_TYPE_ERROR;
        }

        case OT_LESS:
        case OT_LESS_EQUAL:
        case OT_GREATER:
        case OT_GREATER_EQUAL: {
            bool is_left_number_or_var = is_number_or_variable(tree->left);
            bool is_right_number_or_var = is_number_or_variable(tree->right);

            if (is_left_number_or_var && is_right_number_or_var) {
                expression_tree_set_expected_outcome(tree, BOOLEAN);
                break;
            }

            return SEMANTIC_TYPE_ERROR;
        }

        case OT_EQUAL:
        case OT_NOT_EQUAL: {
            expression_tree_set_expected_outcome(tree, BOOLEAN);
            break;
        }

        case OT_IS: {
            bool is_right_type = expression_tree_contains_expected_outcome(tree->right, TYPE);

            // TODO:
            if (is_right_type) {
                expression_tree_set_expected_outcome(tree, BOOLEAN);
                break;
            }
            return SEMANTIC_TYPE_ERROR;
        }

        case OT_MULTIPLY: {
            // if both operands are variable, then the output can be anything
            bool are_both_variables =
                    expression_tree_contains_expected_outcome(tree->left, VARIABLE)
                    && expression_tree_contains_expected_outcome(tree->right, VARIABLE);
            if (are_both_variables) {
                expression_tree_set_expected_outcome(tree, NUMBER_FLOAT);
                expression_tree_add_expected_outcome(tree, NUMBER_INT);
                expression_tree_add_expected_outcome(tree, STRING);
                break;
            }

            // if the left operand is a string and the right is either var or int then the output is string
            bool is_left_string = expression_tree_contains_expected_outcome(tree->left, STRING);
            bool is_right_int_or_var =
                    expression_tree_contains_expected_outcome(tree->right, NUMBER_INT)
                    || expression_tree_contains_expected_outcome(tree->right, VARIABLE);
            if (is_left_string && is_right_int_or_var) {
                expression_tree_set_expected_outcome(tree, STRING);
                break;
            }

            bool is_left_var = expression_tree_contains_expected_outcome(tree->left, VARIABLE);
            if (is_left_var && is_right_int_or_var) {
                expression_tree_set_expected_outcome(tree, NUMBER_INT);
                expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
                expression_tree_add_expected_outcome(tree, STRING);
                break;
            }

            // if both are numbers, the output is number
            bool is_left_int = expression_tree_contains_expected_outcome(tree->left, NUMBER_INT);
            bool is_right_int = expression_tree_contains_expected_outcome(tree->right, NUMBER_INT);
            if (is_left_int && is_right_int) {
                expression_tree_set_expected_outcome(tree, NUMBER_INT);
                break;
            }

            // if both are any number, the output can be any number
            bool is_left_number_or_var = is_number_or_variable(tree->left);
            bool is_right_number_or_var = is_number_or_variable(tree->right);

            if (is_left_number_or_var && is_right_number_or_var) {
                expression_tree_set_expected_outcome(tree, NUMBER_FLOAT);
                expression_tree_add_expected_outcome(tree, NUMBER_INT);
                break;
            }

            return SEMANTIC_TYPE_ERROR;
        }

        case OT_DIVIDE:
            // check if both sub trees are expected to be numbers
            bool is_left_number_or_var = is_number_or_variable(tree->left);
            bool is_right_number_or_var = is_number_or_variable(tree->right);

            if (is_left_number_or_var && is_right_number_or_var) {
                // check if we are dividing by zero
                if (tree->right->is_constant && tree->right->data.num_value == 0) return 1;

                expression_tree_set_expected_outcome(tree, NUMBER_INT);
                expression_tree_add_expected_outcome(tree, NUMBER_FLOAT);
                break;
            }

            return SEMANTIC_TYPE_ERROR;

        default:
            return SYNTAX_ERROR;
    }

    if (g_perform_expression_optimizations) {
        if (tree->left->is_constant && tree->right->is_constant) optimize_tree(tree);
    }

    return OPERATION_OK;
}

int reduce_expression(ListPtr stack, ParserPtr parser) {
    // find the start of the reduced expression
    ParserTokenPtr start = nullptr;
    int code = find_last_handle(stack, &start);
    if (code != OPERATION_OK) return code;

    ListPtr tmp_stack = nullptr;
    list_init(&tmp_stack, DLL_TYPE_PARSER_TOKEN);

    // move all the items from the stack to a temporary list
    move_to_temp_list(stack, tmp_stack, start);

    ExpressionTreePtr reduced_tree = nullptr;

    // first token in stack
    const ParserTokenPtr token = tmp_stack->first->data;

    // now reduce the expression in the temp stack
    switch (tmp_stack->count) {
        // E -> id | int_literal | float_literal | string_literal
        case 1:
            const TokenPtr leaf = token->data.token;
            switch (leaf->type) {
                case TT_ID:

                    // check if variable is declared
                    h_item *variable = nullptr;
                    char *first_presence = nullptr;
                    if (g_expression_var_defined_check) {
                        first_presence = strstr(leaf->Data.str_value, "__");
                        if (first_presence == nullptr || first_presence - leaf->Data.str_value != 0) {
                            // Save current list position
                            void *saved_active = parser->local_tables_list->active;
                            char *saved_variable = nullptr;
                            int current_scope = (int) parser->local_tables_list->count;
                            list_last(parser->local_tables_list);
                            while (list_is_active(parser->local_tables_list) && variable == nullptr) {
                                saved_variable = name_scope(parser, leaf->Data.str_value, current_scope);
                                variable = hash_table_find(parser->local_tables_list->active->data, saved_variable, 0);
                                current_scope--;
                                list_prev(parser->local_tables_list);
                                free(saved_variable);
                                saved_variable = nullptr;
                            }

                            // Restore list position
                            parser->local_tables_list->active = saved_active;
                        }
                    }

                    // create a new leaf expression tree with the variable name
                    ExpressionTreePtr var_tree_leaf = expression_tree_init(VARIABLE);
                    // no variable in local variables lists to use
                    if (first_presence - leaf->Data.str_value == 0) {
                        // it is the global variable
                        var_tree_leaf->data.var_name = strdup(leaf->Data.str_value);

                        variable = hash_table_init_item(var_tree_leaf->data.var_name, true, T_VAR, DT_NONE,
                                                        false, 0, nullptr, nullptr);
                        int result = hash_table_insert(&(parser->global_table), variable);
                        if (result < -1) {
                            list_free(tmp_stack);
                            tmp_stack = nullptr;
                            expression_tree_destroy(var_tree_leaf);
                            return INTERNAL_ERROR;
                        }
                        variable = hash_table_init_item(var_tree_leaf->data.var_name, true, T_VAR, DT_NONE,
                                                        false, 0, nullptr, nullptr);
                        result = hash_table_insert(&(parser->ast->global_variables), variable);
                        if (result < -1) {
                            list_free(tmp_stack);
                            tmp_stack = nullptr;
                            expression_tree_destroy(var_tree_leaf);
                            return INTERNAL_ERROR;
                        }
                    } else if (variable != nullptr) {
                        // local variable declared
                        var_tree_leaf->data.var_name = strdup(variable->key);
                    }

                    if (variable == nullptr && var_tree_leaf->data.var_name == nullptr) {
                        //: TODO its a getter
                        char *concat_name = concat("get_", leaf->Data.str_value);
                        h_item *getter = hash_table_init_item
                        (concat_name, false, T_FUN, DT_NONE, false,
                         0, nullptr, nullptr);
                        free(concat_name);
                        concat_name = nullptr;

                        int result = hash_table_insert(&(parser->global_table), getter);
                        if (result < -1) {
                            parser_destroy(parser);
                            exit(INTERNAL_ERROR);
                        }

                        expression_tree_destroy(var_tree_leaf);
                        var_tree_leaf = expression_tree_init(FUNCALL);
                        if (var_tree_leaf == nullptr) {
                            parser_destroy(parser);
                            exit(INTERNAL_ERROR);
                        }

                        list_init(&(var_tree_leaf->expected_outcome), DLL_TYPE_INT);
                        FunctionCallPtr function_call = malloc(sizeof(FunctionCall));
                        function_call->function_name = strdup(getter->key);
                        if (function_call->function_name == nullptr) {
                            parser_destroy(parser);
                            exit(INTERNAL_ERROR);
                        }

                        if (result == -1) {
                            hash_table_free_item(getter);
                            getter = nullptr;
                        }

                        var_tree_leaf->data.function_ptr = function_call;

                        function_call->arguments = nullptr;
                        list_init(&(function_call->arguments), DLL_TYPE_EXPRESSION_TREE);

                        reduced_tree = var_tree_leaf;

                        break;
                    }
                    if (var_tree_leaf->data.var_name == nullptr) {
                        list_free(tmp_stack);
                        tmp_stack = nullptr;
                        expression_tree_destroy(var_tree_leaf);
                        return INTERNAL_ERROR;
                    }
                    reduced_tree = var_tree_leaf;

                    break;

                case TT_INT_LITERAL:
                case TT_FLOAT_LITERAL:
                    ExpressionTreePtr num_tree_leaf = expression_tree_init(
                        leaf->type == TT_INT_LITERAL ? NUMBER_INT : NUMBER_FLOAT);
                    num_tree_leaf->data.num_value = leaf->Data.num_value;
                    reduced_tree = num_tree_leaf;
                    break;

                case TT_STRING_LITERAL:
                    // create a new leaf expression tree with the variable name
                    ExpressionTreePtr string_tree_leaf = expression_tree_init(STRING);
                    string_tree_leaf->data.str_value = strdup(leaf->Data.str_value);
                    if (string_tree_leaf->data.str_value == nullptr) {
                        list_free(tmp_stack);
                        tmp_stack = nullptr;
                        expression_tree_destroy(string_tree_leaf);
                        return INTERNAL_ERROR;
                    }
                    reduced_tree = string_tree_leaf;
                    break;

                case TT_KEYWORD:
                    switch (leaf->Data.keyword) {
                        case KT_NUM:
                        case KT_STRING:
                        case KT_NULLTYPE:
                            reduced_tree = expression_tree_init(TYPE);
                            if (leaf->Data.keyword == KT_NUM) reduced_tree->data.type_name = strdup("Num");
                            if (leaf->Data.keyword == KT_STRING) reduced_tree->data.type_name = strdup("String");
                            if (leaf->Data.keyword == KT_NULLTYPE) reduced_tree->data.type_name = strdup("Null");
                            break;
                        case KT_NULL:
                            reduced_tree = expression_tree_init(NULL_VALUE);
                            break;
                        default:
                            list_free(tmp_stack);
                            tmp_stack = nullptr;
                            return SEMANTIC_TYPE_ERROR;
                    }
                    break;

                default:
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
            }
            break;

        case 3:
            // check if the first item is '('
            // E -> ( E )
            if (token->type == STACK_ITEM_TERMINAL) {
                // check opening bracket
                if (((TokenPtr) token->data.token)->type != TT_SYMBOL ||
                    ((TokenPtr) token->data.token)->Data.symbol != ST_LPAREN) {
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
                }

                // check closing bracket
                TokenPtr closing_bracket = ((ParserTokenPtr) tmp_stack->last->data)->data.token;
                if (closing_bracket->type != TT_SYMBOL || closing_bracket->Data.symbol != ST_RPAREN) {
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
                }

                // get the expression in the middle
                ParserTokenPtr middle = tmp_stack->first->next->data;

                // if the middle is not non-terminal, then there is an error
                if (middle->type != STACK_ITEM_NON_TERMINAL) {
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
                }

                // the reduced tree is just the expression tree in the middle of brackets
                reduced_tree = middle->data.expr;

                // take ownership of the expression tree
                middle->data.expr = nullptr;
            }
            // E -> E op E
            else {
                // get the operation in the middle
                ParserTokenPtr operation = (ParserTokenPtr) ((ListNode *) tmp_stack->first->next)->data;
                if (operation->type != STACK_ITEM_TERMINAL) {
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
                }

                if (operation->data.token->type == TT_OPERATOR) {
                    reduced_tree = expression_tree_init(OPERATOR);
                    reduced_tree->data.operator_type = operation->data.token->Data.operator_type;
                } else {
                    list_free(tmp_stack);
                    tmp_stack = nullptr;
                    return SYNTAX_ERROR;
                }


                // set the left and right operands
                ParserTokenPtr left_operand = (((ListNode *) tmp_stack->first)->data);
                expression_tree_add_left(reduced_tree, left_operand->data.expr);

                ParserTokenPtr right_operand = (((ListNode *) tmp_stack->last)->data);
                expression_tree_add_right(reduced_tree, right_operand->data.expr);

                // take ownership of the expression sub-trees
                left_operand->data.expr = nullptr;
                right_operand->data.expr = nullptr;

                // check semantics
                if (g_perform_semantic_checks) {
                    int sem_out = check_tree_semantics(reduced_tree);
                    if (sem_out != OPERATION_OK) {
                        list_free(tmp_stack);
                        tmp_stack = nullptr;
                        expression_tree_destroy(reduced_tree);
                        return sem_out;
                    }
                }

                // if enabled, perform optimizations
                if (g_perform_expression_optimizations) optimize_tree(reduced_tree);
            }
            break;

        default:
            list_free(tmp_stack);
            tmp_stack = nullptr;
            return SYNTAX_ERROR;
    }

    ParserTokenPtr new_non_terminal = parser_token_init_non_terminal(reduced_tree);
    if (new_non_terminal == nullptr) {
        // free reduced_tree to avoid memory leak
        expression_tree_destroy(reduced_tree);
        list_free(tmp_stack);
        tmp_stack = nullptr;
        return INTERNAL_ERROR;
    }
    list_append(stack, new_non_terminal);
    list_free(tmp_stack);
    tmp_stack = nullptr;
    return OPERATION_OK;
}

int parse_function_call(ParserPtr parser, ExpressionTreePtr *out_tree) {
    ListNodePtr starting_node = parser->tokens->active;
    TokenPtr starting_token = starting_node->data;

    if (starting_token == nullptr) return INTERNAL_ERROR;

    // check if the token is an "Ifj" keyword for a buildin funcall
    if (starting_token->type == TT_KEYWORD && starting_token->Data.keyword == KT_IFJ) {
        list_next(parser->tokens);
        TokenPtr next_token = parser->tokens->active->data;

        // check if the symbol is "."
        if (!(next_token->type == TT_SYMBOL && next_token->Data.symbol == ST_DOT)) return 3;

        list_next(parser->tokens);
        next_token = parser->tokens->active->data;

        // check the name of the function
        if (next_token->type != TT_ID) return SYNTAX_ERROR;
        int index = get_builtin_id(next_token->Data.str_value);
        if (index == -1) return SYNTAX_ERROR;

        // check the "(" symbol
        list_next(parser->tokens);
        next_token = parser->tokens->active->data;
        if (!(next_token->type == TT_SYMBOL && next_token->Data.symbol == ST_LPAREN)) return 3;

        // return the active element to function id
        list_prev(parser->tokens);

        *out_tree = expression_tree_init(BUILDIN_FUNCALL);
        FunctionCallPtr funcall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
        (*out_tree)->data.function_ptr = funcall;

        int out = parse_funcall(parser, funcall);

        if (out != 0) return out;

        switch (index) {
            case 0: // read_str
                if (funcall->arguments->count != 0) return SEMANTIC_PARAM_ERROR;

                expression_tree_set_expected_outcome(*out_tree, STRING);
                expression_tree_add_expected_outcome(*out_tree, NULL_VALUE);
                break;
            case 1: // read_num
                if (funcall->arguments->count != 0) return SEMANTIC_PARAM_ERROR;

                expression_tree_set_expected_outcome(*out_tree, NUMBER_FLOAT);
                expression_tree_add_expected_outcome(*out_tree, NUMBER_INT);
                expression_tree_add_expected_outcome(*out_tree, NULL_VALUE);
                break;
            case 2: {
                // write
                if (funcall->arguments->count != 1) return SEMANTIC_PARAM_ERROR;
                expression_tree_set_expected_outcome(*out_tree, NULL_VALUE);
                break;
            }
            case 3: {
                // floor
                if (funcall->arguments->count != 1) return SEMANTIC_PARAM_ERROR;

                // check type of param
                bool is_num_or_var = is_number_or_variable(funcall->arguments->first->data);
                if (!is_num_or_var) return SEMANTIC_TYPE_ERROR;

                expression_tree_set_expected_outcome(*out_tree, NUMBER_INT);
                break;
            }
            case 4: {
                // str
                if (funcall->arguments->count != 1) return SEMANTIC_PARAM_ERROR;
                expression_tree_set_expected_outcome(*out_tree, STRING);
                break;
            }
            case 5: {
                // lenght
                if (funcall->arguments->count != 1) return SEMANTIC_PARAM_ERROR;

                bool is_string_or_var = expression_tree_contains_expected_outcome(
                                            funcall->arguments->first->data, STRING)
                                        || expression_tree_contains_expected_outcome(
                                            funcall->arguments->first->data, VARIABLE);

                if (!is_string_or_var) return SEMANTIC_TYPE_ERROR;

                expression_tree_set_expected_outcome(*out_tree, NUMBER_INT);
                break;
            }
            case 6: {
                // substring
                if (funcall->arguments->count != 3) return SEMANTIC_PARAM_ERROR;

                bool is_string_or_var = expression_tree_contains_expected_outcome(
                                            funcall->arguments->first->data, STRING)
                                        || expression_tree_contains_expected_outcome(
                                            funcall->arguments->first->data, VARIABLE);

                if (!is_string_or_var) return SEMANTIC_TYPE_ERROR;

                bool is_second_num = is_number_or_variable(funcall->arguments->first->next->data);
                bool is_third_num = is_number_or_variable(funcall->arguments->first->next->next->data);

                if (!is_second_num || !is_third_num) return SEMANTIC_TYPE_ERROR;

                expression_tree_set_expected_outcome(*out_tree, STRING);
                expression_tree_add_expected_outcome(*out_tree, NULL_VALUE);
                break;
            }
            case 7: // strcmp
            {
                if (funcall->arguments->count != 2) return SEMANTIC_PARAM_ERROR;

                bool first_is_string_or_var = expression_tree_contains_expected_outcome(
                                                  funcall->arguments->first->data, STRING)
                                              || expression_tree_contains_expected_outcome(
                                                  funcall->arguments->first->data, VARIABLE);

                bool second_is_string_or_var = expression_tree_contains_expected_outcome(
                                                   funcall->arguments->first->next->data, STRING)
                                               || expression_tree_contains_expected_outcome(
                                                   funcall->arguments->first->next->data, VARIABLE);

                if (!first_is_string_or_var || !second_is_string_or_var) return SEMANTIC_TYPE_ERROR;

                expression_tree_set_expected_outcome(*out_tree, NUMBER_INT);
                break;
            }
            case 8: // ord
                if (funcall->arguments->count != 2) return SEMANTIC_PARAM_ERROR;

                bool first_is_string_or_var = expression_tree_contains_expected_outcome(
                                                  funcall->arguments->first->data, STRING)
                                              || expression_tree_contains_expected_outcome(
                                                  funcall->arguments->first->data, VARIABLE);

                bool second_is_num_or_var = expression_tree_contains_expected_outcome(
                                                funcall->arguments->first->next->data, NUMBER_INT)
                                            || expression_tree_contains_expected_outcome(
                                                funcall->arguments->first->next->data, VARIABLE);

                if (!first_is_string_or_var || !second_is_num_or_var) return SEMANTIC_TYPE_ERROR;

                expression_tree_set_expected_outcome(*out_tree, NUMBER_INT);
                break;
            case 9: // chr
            {
                if (funcall->arguments->count != 1) return SEMANTIC_PARAM_ERROR;

                bool first_is_num_or_var = is_number_or_variable(funcall->arguments->first->data);
                if (!first_is_num_or_var) return SEMANTIC_TYPE_ERROR;
                expression_tree_set_expected_outcome(*out_tree, STRING);
                break;
            }
        }

        return OPERATION_OK;
    }

    // check if this is user defined funcall
    TokenPtr next_token = ((TokenPtr) ((ListNodePtr) starting_node->next)->data);
    if (starting_token->type == TT_ID
        && starting_node->next != nullptr
        && next_token->type == TT_SYMBOL
        && next_token->Data.symbol == ST_LPAREN) {
        *out_tree = expression_tree_init(FUNCALL);
        FunctionCallPtr funcall = (FunctionCallPtr) malloc(sizeof(FunctionCall));
        (*out_tree)->data.function_ptr = funcall;

        int out = parse_funcall(parser, funcall);

        char *int_string = int_to_string(funcall->arguments->count);
        char *new_name = concat(funcall->function_name, int_string);
        free(funcall->function_name);
        funcall->function_name = nullptr;
        free(int_string);
        int_string = nullptr;
        funcall->function_name = new_name;

        // check for function declaration and parameters count
        list_first(parser->ast->functions);
        bool declared = false;
        bool correct_params_count = false;
        if (list_is_active(parser->ast->functions) == false) return INTERNAL_ERROR;
        while (list_is_active(parser->ast->functions)) {
            FunctionPtr function = list_get_data(parser->ast->functions);
            if (strcmp(function->name, funcall->function_name) == 0) {
                declared = true;
                if (function->params->count == funcall->arguments->count) {
                    correct_params_count = true;
                }
            }
            list_next(parser->ast->functions);
        }
        if (declared == false) {
            h_item *function = hash_table_init_item
            (funcall->function_name, false, T_NONE, DT_NONE, false,
             funcall->arguments->count, nullptr, nullptr);
            int result = hash_table_insert(&(parser->global_table), function);
            if (result < -1) { exit(INTERNAL_ERROR); }
        } else {
            if (correct_params_count == false)
                return SEMANTIC_PARAM_ERROR;
        }


        if (out != 0) return out;

        return OPERATION_OK;
    }

    // this is not a funcall, reset to starting state and continue parsing expression
    // set active token to the same one at start
    parser->tokens->active = starting_node;
    return -1;
}

int parse_expression(ParserPtr parser, ExpressionTreePtr *out_tree) {
    ExpressionTreePtr tree = nullptr;

    // check if this is a funcall
    int out = parse_function_call(parser, &tree);
    switch (out) {
        case 0: // success - was a funcall
            *out_tree = tree;
            return OPERATION_OK;
        case -1: // success - was not a funcall
            break; // continue parsing expression
        default: // error
            return out; // propagate error back to caller
    }

    // initialise the stack for the temp trees
    ListPtr stack;
    list_init(&stack, DLL_TYPE_PARSER_TOKEN);
    // push '$'
    list_append(stack, parser_token_init_bottom());
    list_first(stack);

    bool finished = false;
    int error_code = OPERATION_OK;

    while ((!finished) && (error_code == OPERATION_OK)) {
        ParserTokenPtr top_most_terminal = find_top_terminal(stack);
        if (top_most_terminal == nullptr) {
            error_code = INTERNAL_ERROR;
            break;
        }

        int top_most_terminal_index;
        if (top_most_terminal->type == STACK_ITEM_BOTTOM)
            top_most_terminal_index = IDX_DOLLAR;
        else
            top_most_terminal_index = token_to_table_index(top_most_terminal->data.token);

        // get the index to the table of the next token
        int index = 0;
        if (!list_is_active(parser->tokens)) // if there are no more tokens, use $
            index = IDX_DOLLAR;
        else {
            TokenPtr next_token = parser->tokens->active->data;
            index = token_to_table_index(next_token);
        }

        switch (PRECEDENCE_TABLE[top_most_terminal_index][index]) {
            case TR_OPEN: // SHIFT
                // add handle after last terminal
                list_insert_after(stack, parser_token_init_handle());
                // append the new terminal
                {
                    TokenPtr next_token = parser->tokens->active->data;
                    TokenPtr new_token = token_copy(next_token);
                    if (new_token != nullptr)
                        list_append(stack, parser_token_init_terminal(new_token));
                    else {
                        error_code = INTERNAL_ERROR;
                        break;
                    }
                }

                // advance to the next token
                list_next(parser->tokens);
                break;

            case TR_CLOSE: // REDUCE
            {
                int res = reduce_expression(stack, parser);
                if (res != OPERATION_OK) {
                    error_code = res;
                }
            }
            break;

            case TR_EQUAL:
                // add the new token to stack
            {
                TokenPtr next_token = parser->tokens->active->data;
                TokenPtr new_token = token_copy(next_token);
                if (new_token != nullptr)
                    list_append(stack, parser_token_init_terminal(new_token));
                else {
                    error_code = INTERNAL_ERROR;
                }
            }
                // advance to the next token
                list_next(parser->tokens);
                break;

            case TR_EMPTY: // ERROR
                // if the top most terminal is $, then accept
                if (top_most_terminal->type == STACK_ITEM_BOTTOM)
                    goto accept;
                error_code = SYNTAX_ERROR;
                break;

            case TR_ACCEPT: // FINISHED
            accept:
                list_first(stack); // the first element is $, skip it
                list_next(stack);

                ParserTokenPtr node = (ParserTokenPtr) list_get_data(stack);
                if (node == nullptr) {
                    return SYNTAX_ERROR;
                }
                tree = node->data.expr;
                node->data.expr = nullptr;
                finished = true;
                break;
        }
    }

    list_free(stack);
    stack = nullptr;

    if (error_code != OPERATION_OK) {
        if (tree != nullptr) {
            expression_tree_destroy(tree);
        }
        return error_code;
    }

    *out_tree = tree;
    return OPERATION_OK;
}
