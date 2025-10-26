//
// Created by Matěj on 26.10.2025.
//
#include <stdio.h>
#include "list.h"
#include <stdlib.h>

void list_init(List* list, DLLDataType type) {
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
void list_first(List* list) {
    if (list)
        list->active = list->first;
}
void list_next(List* list) {
    if (list && list->active)
        list->active = list->active->next;
}
void* list_get_data(List* list) {
    if (!list || !list->active) return NULL;
    return list->active->data;
}
