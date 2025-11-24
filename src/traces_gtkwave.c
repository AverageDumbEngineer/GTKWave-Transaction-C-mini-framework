#include "traces_gtkwave.h"

#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>

#include "linked_list.h"

typedef struct {
        list_node_t list;
        uint64_t    time;
        const char *color;
        const char *name;
        const char *value;
} traces_value_t;

typedef struct {
        list_node_t list;
        const char *name;
        const char *default_value;
        const char *default_color;
} traces_trace_t;

typedef struct {
        list_node_t list;
        uint64_t    time;
        const char *name;
} traces_marker_t;

typedef struct {
        list_node_t      traces_list;
        traces_trace_t  *traces_list_tail;
        size_t           traces_next_id;

        list_node_t      markers_list;
        traces_marker_t *markers_list_tail;

        list_node_t      *traces_value_array;
        traces_value_t  **traces_value_tails_array;
} traces_state_t;

static traces_state_t state;



// user functions
trace_id_t traces_new(const char *name, const char *default_value, const char *default_color)
{
        traces_trace_t *trace = calloc(sizeof(traces_trace_t), 1);
        trace->name          = name;
        trace->default_value = default_value;
        trace->default_color = default_color;
        list_init(&trace->list);

        list_add_after((list_node_t *)state.traces_list_tail, &trace->list);
        return state.traces_next_id++;
}


void traces_place_marker(const char *name, uint64_t time)
{
        traces_marker_t *marker = calloc(sizeof(traces_marker_t), 1);
        marker->name = name;
        marker->time = time;
        list_init(&marker->list);

        list_add_after((list_node_t *) state.markers_list_tail, &marker->list);
}


list_node_t *find_appropriate_trace_node(trace_id_t id, uint64_t time)
{
        if (state.traces_value_tails_array[id] == NULL) {
                // it's the first element in the array
                return state.traces_value_array + id;
        }

        // let's check, that it is not supposed to be the last one
        // more often, than not, it will be the last node
        traces_value_t *tail = state.traces_value_tails_array[id];
        if (tail->time <= time) {
                return &tail->list;
        }

        // well, the optimization did not work, wth is the user doing
        // let's just search through the whole list
        list_node_t *node = state.traces_value_array[id].next;
        while (node != NULL) {
                traces_value_t *value = (traces_value_t *) node;
                traces_value_t *next  = (traces_value_t *) node->next;

                if (value->time <= time && next->time >= time) {
                        return node;
                }
                node = node->next;
        }

        // wait? How did we get here????
        return NULL;
}


void traces_set_value(trace_id_t id, const char *value, const char *color, uint64_t time)
{
        // Creating a value node
        traces_value_t *value_node = calloc(sizeof(traces_value_t), 1);
        value_node->value = value;
        value_node->color = color;
        value_node->time  = time;
        list_init(&value_node->list);

        // Puting it in a list, and not forgeting to update the tale
        list_node_t *after_node = find_appropriate_trace_node(id, time);
        if (
                list_is_empty(state.traces_value_array + id)
             || ((list_node_t *) state.traces_value_tails_array[id]) == after_node
        ) {
                state.traces_value_tails_array[id] = (traces_value_t *) &value_node->list;
        }

        list_add_after(after_node, &value_node->list);
}


// helper functions, not supposed to be called by you! EVER!
void traces_init(void)
{
        list_init(&state.traces_list);
        list_init(&state.markers_list);
        state.traces_list_tail   = (traces_trace_t *) &state.traces_list;
        state.markers_list_tail  = (traces_marker_t *) &state.markers_list;
        state.traces_value_array       = NULL;
        state.traces_value_tails_array = NULL;
        state.traces_next_id     = 0;
}


void traces_destroy(void)
{
        size_t length = state.traces_next_id;
        for (size_t i = 0; i < length; i++) {
                list_node_t *trace = state.traces_value_array + i;
                list_clear(trace);
        }
        free(state.traces_value_array);

        list_clear(&state.traces_list);
        list_clear(&state.markers_list);

        traces_init();
}


void traces_process_end_of_definitions(void)
{
        size_t length = state.traces_next_id;
        state.traces_value_array       = calloc(sizeof(list_node_t), length);
        state.traces_value_tails_array = calloc(sizeof(traces_value_t *), length);
        for (size_t i = 0; i < length; i++) {
                list_node_t *trace = state.traces_value_array + i;
                list_init(trace);
                state.traces_value_tails_array[i] = NULL;
        }
}

void traces_print_output(void)
{
        size_t length = state.traces_next_id;

        traces_trace_t *trace = (traces_trace_t *) state.traces_list.next;
        for (size_t i = 0; i < length; i++) {
                printf("$name %s\n", trace->name);

                list_node_t *node = state.traces_value_array[i].next;
                const char *prev_color = NULL;

                if (node != NULL) {
                        traces_value_t *first = (traces_value_t *)node;
                        if (first->time != 0ull) printf("#0 ?%s?%s\n", trace->default_color, trace->default_value);
                        prev_color = trace->default_color;
                }
                else {
                      printf("#0 ?%s?%s\n", trace->default_color, trace->default_value);
                }

                while (node != NULL) {
                        traces_value_t *value = (traces_value_t *)node;

                        printf("#%" PRIu64, value->time);
                        if (value->color != prev_color) {
                                printf(" ?%s?%s\n", value->color, value->value);
                                prev_color = value->color;
                        }
                        else {
                                printf(" %s\n", value->value);
                        }

                        node = node->next;
                }

                if (i + 1 != length) {
                        printf("$next\n");
                }
                trace = (traces_trace_t *) trace->list.next;
        }

        traces_marker_t *marker = (traces_marker_t *) state.markers_list.next;
        for (char letter = 'A'; letter < 'Z' && marker != NULL; letter++) {
                printf("M%c" PRIu64 " %s\n", letter, marker->time, marker->name);
                marker = (traces_marker_t *) marker->list.next;
        }

        printf("$finish\n");
}