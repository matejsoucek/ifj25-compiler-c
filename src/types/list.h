//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_LIST_H
#define IFJ25_COMPILER_LIST_H
#include <stddef.h>

/* --- Data structures --- */

typedef enum DLLDataType {
    DLL_TYPE_TOKEN,
    DLL_TYPE_STATEMENT,
    DLL_TYPE_UNKNOWN,
} DLLDataType;

typedef struct ListNode {
    struct ListNode* next;
    struct ListNode* prev;
    void* data;
} ListNode;

typedef struct List {
    DLLDataType type;
    ListNode* first;
    ListNode* active;
    ListNode* last;
    size_t count;
} List;

/* --- Function prototypes -- */

void list_init(List* list);

void list_free(List* list);

int list_append(List* list, void* data);

/* TODO: ... */

#endif //IFJ25_COMPILER_LIST_H