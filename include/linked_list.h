#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <stddef.h>

typedef struct {
    void *next;
} list_node_t;

typedef list_node_t list_node_t;

void list_init(list_node_t *list);
void list_destroy(list_node_t *list);

void list_add_after(list_node_t *list, list_node_t *node);
void list_delete_after(list_node_t *list);
void list_clear(list_node_t *list);
list_node_t *list_next(list_node_t *list);

int list_is_empty(list_node_t *list);
size_t list_get_length(list_node_t *list);

#endif