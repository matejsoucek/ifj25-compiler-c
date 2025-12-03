//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_LIST_H
#define IFJ25_COMPILER_LIST_H
#include <stddef.h>
#include "token.h"

/* --- Data structures --- */

typedef enum DLLDataType {
    DLL_TYPE_TOKEN,
    DLL_TYPE_STATEMENT,
    DLL_TYPE_TABLE,
    DLL_TYPE_EXPRESSION_TREE,
    DLL_TYPE_PARSER_TOKEN,
    DLL_TYPE_FUNCTION,
    DLL_TYPE_INT,
    DLL_TYPE_UNKNOWN
} DLLDataType;

typedef struct ListNode {
    struct ListNode* next;
    struct ListNode* prev;
    union {
        void* data;
        int value;
    };
} ListNode, *ListNodePtr;

typedef struct List {
    DLLDataType type;
    ListNode *first;
    ListNode *active;
    ListNode *last;
    size_t count;
} List, *ListPtr;

/* --- Function prototypes -- */

void list_init(List **list, DLLDataType type);

bool list_is_empty(List *list);

bool list_is_active(List *list);

int list_append(List *list, void *data);

int list_prepend(List *list, void *data);

int list_insert_after(List *list, void *data);

int list_insert_before(List *list, void *data);

void list_first(List *list);

void list_last(List *list);

void list_next(List *list);

void list_prev(List *list);

void *list_get_data(List *list);

void *list_get_first(List *list);

void *list_get_last(List *list);

void list_set_data(List *list, void *data);

void list_delete_first(List *list);

void list_delete_active(List *list);

void list_delete_last(List *list);

void list_delete_after(List *list);

void list_delete_before(List *list);

void list_free(List *list);

int list_append_int(List *list, int value);


/* TODO: ... */

#endif //IFJ25_COMPILER_LIST_H
