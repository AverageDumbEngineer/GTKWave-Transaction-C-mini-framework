#ifndef VCD_READER_H
#define VCD_READER_H

#include <stdint.h>

// All methods here are weakly implemented in main, so define only those
// you truly need, and ignore other

// these methods are what main loop calls to initialize, destroy and use the behavior of
// a specific transaction filter
void vcd_initialize(void);
void vcd_destroy(void);


// register functions are called before the data of their values is known or should be processed
// all strings should be copied, as they are not saved automatically
void vcd_define_variable(
    char    *type,
    int      width,
    int      id,
    char    *name
);

void vcd_define_name(char *name);
void vcd_define_min_time(uint64_t min_time);
void vcd_define_max_time(uint64_t max_time);
void vcd_define_max_seqn(int max_seqn);
void vcd_define_seqn(int seqn, char *name);

void vcd_end_of_definitions(void);

void vcd_set_time(uint64_t time);
void vcd_update_value(int id, char *value);

#endif // VCD_READER_H
