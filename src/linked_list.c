#include "linked_list.h"

#include <stdlib.h>

void list_init(list_node_t *list)
{
        list->next = NULL;
}


void list_destroy(list_node_t *list)
{
        list_clear(list);
        list->next = NULL;
}


void list_add_after(list_node_t *list, list_node_t *node)
{
        list_node_t *buffer = list->next;
        list->next = node;
        node->next = buffer;
}


void list_delete_after(list_node_t *list)
{
        list_node_t *buffer = list->next;
        if (buffer != NULL) {
                list->next = buffer->next;
                free(buffer);
        }
}


void list_clear(list_node_t *list)
{
        while (!list_is_empty(list)) {
                list_delete_after(list);
        }
}


list_node_t *list_next(list_node_t *list)
{
        return list->next;
}


int list_is_empty(list_node_t *list)
{
        return list->next == NULL;
}


size_t list_get_length(list_node_t *list)
{
        for (size_t i = 0;; i++) {
                if (list_is_empty(list)) return i;
                list = list_next(list);
        }
}