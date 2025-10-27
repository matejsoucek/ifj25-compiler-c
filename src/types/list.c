//
// Created by Matěj on 26.10.2025.
//
#include <stdio.h>
#include "list.h"
#include <stdlib.h>
#include "token.h"

void list_init(List* list, DLLDataType type) {
    //TODO rozlisne pro typy
    if (list == NULL) {
        return;
    }
    list->first = NULL;
    list->last = NULL;
    list->active = NULL;
    list->count = 0;
    list->type = type;
}
bool list_is_empty(List* list) {
    if (list == NULL){
        return true;
    }
    else if (list->first == NULL){
        return true;
    }
    else{
        return false;
    }
}

bool list_is_active(List* list) {
    if (list != NULL && list->active != NULL) {
        return true;
    }
    return false;
}

int list_append(List* list, void* data) {
    ListNode* new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = NULL;
    new_node->prev = list->last;
    if (list->last == NULL) {
        list->first = new_node;
    }
    else {
        list->last->next = new_node;
    }
    list->last = new_node;
    list->count++;
    return 0;
}
int list_prepend(List* list, void* data) {
    ListNode* new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = list->active;
    new_node->prev = NULL;
    if (list->first == NULL) {
        list->last = new_node;
    }
    else {
        list->first->prev = new_node;
    }
    list->first = new_node;
    list->count++;
    return 0;
}

int list_insert_after(List* list, void* data) {
    ListNode* new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->prev = list->active;
    new_node->next = list->active->next;
    if (list->active->next == NULL) {
        list->last = new_node;
    }
    else {
        list->active->next->prev = new_node;
    }
    list->active->next = new_node;
    list->count++;
    return 0;
}

int list_insert_before(List* list, void* data) {
    ListNode* new_node = malloc(sizeof(ListNode));
    if (new_node == NULL) {
        return -1;
    }
    new_node->data = data;
    new_node->next = list->active;
    new_node->prev = list->active->prev;
    if (list->active->prev == NULL) {
        list->first = new_node;
    }
    else {
        list->active->prev->next = new_node;
    }
    list->active->prev = new_node;
    list->count++;
    return 0;
}

void list_first(List* list) {
    if (list)
        list->active = list->first;
}
void list_last(List* list) {
    if (list) {
        list->active = list->last;
    }
}

void list_next(List* list) {
    if (list && list->active)
        list->active = list->active->next;
}

void list_prev(List* list) {
    if (list && list->active) {
        list->active = list->active->prev;
    }
}

void* list_get_data(List* list) {
    if (list == NULL || list->active == NULL) {
        return NULL;
    }
    return list->active->data;
}

void* list_get_first(List* list) {
    if (list == NULL || list->first == NULL) {
        return NULL;
    }
    return list->first->data;
}

void* list_get_last(List* list) {
    if (list == NULL || list->last == NULL) {
        return NULL;
    }
    return list->last->data;
}

void list_set_data(List* list, void* data) {
    if (list != NULL && list->active != NULL) {
        list->active->data = data;
    }
}

void list_delete_first(List* list) {
    if (list == NULL || list->active == NULL) {
        return;
    }
    ListNode* node = list->first;

    switch (list->type) {
        case DLL_TYPE_TOKEN:
            //TODO
            break;
        case DLL_TYPE_STATEMENT:
            //TODO
            break;
        case DLL_TYPE_UNKNOWN:
            //TODO
            break;
    }
    list->first = node->next;
    if (list->first == NULL) {
        list->last = NULL;
    }
    else {
        list->first->prev = NULL;
    }
    free(node);
    list->count--;
}

void list_delete_last(List* list) {
    if (list == NULL || list->active == NULL) {
        return;
    }
    ListNode* node = list->last;

    switch (list->type) {
        case DLL_TYPE_TOKEN:
            //TODO
            break;
        case DLL_TYPE_STATEMENT:
            //TODO
            break;
        case DLL_TYPE_UNKNOWN:
            //TODO
            break;
    }
    list->last = node->prev;
    if (list->last == NULL) {
        list->first = NULL;
    }
    else {
        list->last->next = NULL;
    }
    free(node);
    list->count--;
}

void list_delete_after(List* list) {
    if (list == NULL || list->active == NULL || list->active->next == NULL) {
        return;
    }
    ListNode* node = list->active->next;
    list->active->next = node->next;
    if (node->next == NULL) {
        list->last = list->active;
    }
    else {
        node->next->prev = list->active;
    }
    switch (list->type) {
        case DLL_TYPE_TOKEN:
            //TODO
            break;
        case DLL_TYPE_STATEMENT:
            //TODO
            break;
        case DLL_TYPE_UNKNOWN:
            //TODO
            break;
    }
    free(node);
    list->count--;
}

void list_delete_before(List* list) {
    if (list == NULL || list->active == NULL || list->active->prev == NULL) {
        return;
    }
    ListNode* node = list->active->prev;
    list->active->prev = node->prev;
    if (node->prev == NULL) {
        list->first = list->active;
    }
    else {
        node->prev->next = list->active;
    }
    switch (list->type) {
        case DLL_TYPE_TOKEN:
            //TODO
            break;
        case DLL_TYPE_STATEMENT:
            //TODO
            break;
        case DLL_TYPE_UNKNOWN:
            //TODO
            break;
    }
    free(node);
    list->count--;
}

void list_free(List* list) {
    if (!list) return;

    ListNode* current_node = list->first;
    while (current_node) {
        ListNode* next = current_node->next;

        switch (list->type) {
            case DLL_TYPE_TOKEN:
                //TODO
                break;

            case DLL_TYPE_STATEMENT:
                // TODO
                break;

            case DLL_TYPE_UNKNOWN:
                // TODO
                break;
        }

        free(current_node);
        current_node = next;
    }
    list->first = NULL;
    list->last = NULL;
    list->active = NULL;
    list->count = 0;
}



