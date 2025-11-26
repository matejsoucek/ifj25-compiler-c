//
// Created by Matěj on 26.10.2025.
//
#include <stdio.h>
#include "list.h"
#include <stdlib.h>

#include "ast.h"
#include "statement.h"
#include "token.h"
#include "error_codes.h"
#include "parser-token.h"
#include "parser/symtable.h"


void list_init(List **list, DLLDataType type) {
    if (list == NULL) {
        return;
    }

    // alloc list
    auto new_list = (ListPtr) malloc(sizeof(List));
    if (new_list == nullptr) {
        exit(INTERNAL_ERROR);
    }

    new_list->first = NULL;
    new_list->last = NULL;
    new_list->active = NULL;
    new_list->count = 0;
    new_list->type = type;
    *list = new_list;
}

bool list_is_empty(List *list) {
    if (list == NULL) {
        return true;
    }
    if (list->first == NULL) {
        return true;
    }
    return false;
}

bool list_is_active(List *list) {
    if (list != NULL && list->active != NULL) {
        return true;
    }
    return false;
}

int list_append(List *list, void *data) {
    ListNode *new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = NULL;
    new_node->prev = list->last;
    if (list->last == NULL) {
        list->first = new_node;
    } else {
        list->last->next = new_node;
    }
    list->last = new_node;
    list->count++;
    return 0;
}

int list_append_int(List *list, const int value) {
    ListNode *new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->value = value;
    new_node->next = NULL;
    new_node->prev = list->last;
    if (list->last == NULL) {
        list->first = new_node;
    } else {
        list->last->next = new_node;
    }
    list->last = new_node;
    list->count++;
    return 0;
}

int list_prepend(List *list, void *data) {
    ListNode *new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = list->first;
    new_node->prev = NULL;
    if (list->first == NULL) {
        list->last = new_node;
    } else {
        list->first->prev = new_node;
    }
    list->first = new_node;
    list->count++;
    return 0;
}

int list_insert_after(List *list, void *data) {
    ListNode *new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->prev = list->active;
    new_node->next = list->active->next;
    if (list->active->next == NULL) {
        list->last = new_node;
    } else {
        list->active->next->prev = new_node;
    }
    list->active->next = new_node;
    list->count++;
    return 0;
}

int list_insert_before(List *list, void *data) {
    ListNode *new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = list->active;
    new_node->prev = list->active->prev;
    if (list->active->prev == NULL) {
        list->first = new_node;
    } else {
        list->active->prev->next = new_node;
    }
    list->active->prev = new_node;
    list->count++;
    return 0;
}

void list_first(List *list) {
    if (list)
        list->active = list->first;
}

void list_last(List *list) {
    if (list) {
        list->active = list->last;
    }
}

void list_next(List *list) {
    if (list && list->active)
        list->active = list->active->next;
}

void list_prev(List *list) {
    if (list && list->active) {
        list->active = list->active->prev;
    }
}

void *list_get_data(List *list) {
    if (list == NULL || list->active == NULL) {
        return NULL;
    }
    return list->active->data;
}

void *list_get_first(List *list) {
    if (list == NULL || list->first == NULL) {
        return NULL;
    }
    return list->first->data;
}

void *list_get_last(List *list) {
    if (list == NULL || list->last == NULL) {
        return NULL;
    }
    return list->last->data;
}

void list_set_data(List *list, void *data) {
    if (list != NULL && list->active != NULL) {
        list->active->data = data;
    }
}

void list_clear_node(DLLDataType type, ListNode *node) {
    if (node == NULL) {
        return;
    }

    if (node->data != NULL) {
        switch (type) {
            case DLL_TYPE_TOKEN:
                token_destroy((TokenPtr) node->data);
                break;
            case DLL_TYPE_STATEMENT:
                statement_destroy((StatementPtr) node->data);
                break;
            case DLL_TYPE_TABLE:
                hash_table_free((hash_table *) node->data);
                break;
            case DLL_TYPE_EXPRESSION_TREE:
                expression_tree_destroy((ExpressionTreePtr) node->data);
                break;
            case DLL_TYPE_PARSER_TOKEN:
                parser_token_destroy((ParserTokenPtr) node->data);
                break;
            case DLL_TYPE_FUNCTION:
                free_function((FunctionPtr) node->data);
                break;

            case DLL_TYPE_INT:

                break;
            default:
                break;
        }
    }
}

void list_delete_first(List *list) {
    if (list == NULL || list->first == NULL) {
        return;
    }

    if (list->first == list->active) {
        list->active = nullptr;
    }

    ListNode *node = list->first;

    list_clear_node(list->type, node);

    list->first = node->next;
    if (list->first == NULL) {
        list->last = NULL;
    } else {
        list->first->prev = NULL;
    }
    free(node);
    node = nullptr;
    list->count--;
}

void list_delete_active(List *list) {
    if (list == NULL || list->active == NULL) {
        return;
    }

    if (list->first == list->active) {
        list_delete_first(list);
    } else {
        list_prev(list);
        list_delete_after(list);
    }
}

void list_delete_last(List *list) {
    if (list == NULL || list->last == NULL) {
        return;
    }

    if (list->last == list->active) {
        list->active = nullptr;
    }

    ListNode *node = list->last;

    list_clear_node(list->type, node);

    list->last = node->prev;
    if (list->last == NULL) {
        list->first = NULL;
    } else {
        list->last->next = NULL;
    }
    free(node);
    node = nullptr;
    list->count--;
}

void list_delete_after(List *list) {
    if (list == NULL || list->active == NULL || list->active->next == NULL) {
        return;
    }
    ListNode *node = list->active->next;
    list->active->next = node->next;
    if (node->next == NULL) {
        list->last = list->active;
    } else {
        node->next->prev = list->active;
    }

    list_clear_node(list->type, node);

    free(node);
    node = nullptr;
    list->count--;
}

void list_delete_before(List *list) {
    if (list == NULL || list->active == NULL || list->active->prev == NULL) {
        return;
    }
    ListNode *node = list->active->prev;
    list->active->prev = node->prev;
    if (node->prev == NULL) {
        list->first = list->active;
    } else {
        node->prev->next = list->active;
    }

    list_clear_node(list->type, node);

    free(node);
    node = nullptr;
    list->count--;
}

void list_free(List *list) {
    if (!list) return;

    ListNode *current_node = list->first;
    while (current_node) {
        ListNode *next = current_node->next;

        list_clear_node(list->type, current_node);

        free(current_node);
        current_node = nullptr;
        current_node = next;
    }
    list->first = NULL;
    list->last = NULL;
    list->active = NULL;
    list->count = 0;

    free(list);
    list = nullptr;
}
