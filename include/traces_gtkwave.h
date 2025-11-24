#ifndef TRACES_GTKWAVE_H
#define TRACES_GTKWAVE_H

#include <stdint.h>

// these don't allocate any memory for the string nor dupe it


typedef size_t trace_id_t;
// this shall only be called in the definitions section
// and if used later, will throw an error
trace_id_t traces_new(const char *name, const char *default_value, const char *default_color);


void traces_set_value(trace_id_t id, const char *value, const char *color, uint64_t time);
void traces_place_marker(const char *name, uint64_t time);


// don't ever call these functions yourself
void traces_init(void);
void traces_destroy(void);

void traces_process_end_of_definitions(void);
void traces_print_output(void);

#endif