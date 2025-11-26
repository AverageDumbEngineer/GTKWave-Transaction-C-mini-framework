#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vcd_reader.h"
#include "traces_gtkwave.h"

// It serves only 2 purposes: parsing vcd, and calling functions from vcd_reader.h
// based on what it has parsed. It's simple, dumb, and ugly


int process_definitions(char *line);
int process_data_dump(char *line);

static char *data_end_marker = NULL;

int main()
{
    traces_init();
    vcd_initialize();

    int  is_end_of_definitions = 0;
    char buf[1024];
    int  is_end_of_vcd = 0;
    while (!feof(stdin) && !is_end_of_vcd) {
        char *res = fgets(buf, 1024, stdin);
        if (res == NULL) break;

        if (!is_end_of_definitions) {
            is_end_of_definitions = process_definitions(buf);
            if (is_end_of_definitions) {
                vcd_end_of_definitions();
                traces_process_end_of_definitions();
            }
        }
        else {
            is_end_of_vcd = process_data_dump(buf);
        }
    }

    traces_print_output();
    fflush(stdout);

    vcd_destroy();
    traces_destroy();

    return 0;
}

// this here is a bare minimum, i don't think i need more? TODO:
// timescale seems pretty useless right now, and im not sure if it will give me 2 values at once
// scope is also weird?
// $upscope is some incomprehensible horror, I guess

#define VCD_VAR_DEFINITION "$var"
#define VCD_END_DEFINITIONS "$enddefinitions"

#define VCD_HELPER_COMMENT  "$comment"
#define VCD_HELPER_DATA     "data_start"
#define VCD_HELPER_NAME     "name"
#define VCD_HELPER_MIN_TIME "min_time"
#define VCD_HELPER_MAX_TIME "max_time"
#define VCD_HELPER_MAX_SEQN "max_seqn"
#define VCD_HELPER_SEQN     "seqn"

#define VCD_HELPER_DATA_END "$comment data_end "

// this doesn't need to be pretty, it just needs to be functional
// this is not COPIUM

// 1 - if end of definitions
int process_definitions(char *line)
{
    if (!strncmp(line, VCD_HELPER_COMMENT, sizeof(VCD_HELPER_COMMENT) - 1)) {
        char *str = line + sizeof(VCD_HELPER_COMMENT);

        if (!strncmp(str, VCD_HELPER_DATA, sizeof(VCD_HELPER_DATA) - 1)) {
            str = str + sizeof(VCD_HELPER_DATA);
            *strchr(str, ' ') = '\0';

            data_end_marker = calloc(strlen(str) + 1 + sizeof(VCD_HELPER_DATA_END), sizeof(char));
            strcpy(data_end_marker, VCD_HELPER_DATA_END);
            strcpy(data_end_marker + sizeof(VCD_HELPER_DATA_END) - 1, str);
        }
        else if (!strncmp(str, VCD_HELPER_NAME, sizeof(VCD_HELPER_NAME) - 1)) {
            str = str + sizeof(VCD_HELPER_NAME);
            *strchr(str, ' ') = '\0';

            vcd_define_name(str);
        }
        else if (!strncmp(str, VCD_HELPER_MIN_TIME, sizeof(VCD_HELPER_MIN_TIME) - 1)) {
            str = str + sizeof(VCD_HELPER_MIN_TIME);
            *strchr(str, ' ') = '\0';

            vcd_define_min_time(strtoull(str, NULL, 10));
        }
        else if (!strncmp(str, VCD_HELPER_MAX_TIME, sizeof(VCD_HELPER_MAX_TIME) - 1)) {
            str = str + sizeof(VCD_HELPER_MAX_TIME);
            *strchr(str, ' ') = '\0';

            vcd_define_max_time(strtoull(str, NULL, 10));
        }
        else if (!strncmp(str, VCD_HELPER_MAX_SEQN, sizeof(VCD_HELPER_MAX_SEQN) - 1)) {
            str = str + sizeof(VCD_HELPER_MAX_SEQN);
            *strchr(str, ' ') = '\0';

            vcd_define_max_seqn(atoi(str));
        }
        else if (!strncmp(str, VCD_HELPER_SEQN, sizeof(VCD_HELPER_SEQN) - 1)) {
            str = str + sizeof(VCD_HELPER_SEQN);
            char *name =  strchr(str, ' ') + 1;
            name[-1] = '\0';
            *strchr(name, ' ') = '\0';

            vcd_define_seqn(atoi(str), name);
        }
    }
    else if (!strncmp(line, VCD_VAR_DEFINITION, sizeof(VCD_VAR_DEFINITION) - 1)) {
        char *type  = line + sizeof(VCD_VAR_DEFINITION);
        char *width = strchr(type, ' ') + 1;
        width[-1] = '\0';
        char *id    = strchr(width, ' ') + 1;
        id[-1] = '\0';
        char *name  = strchr(id, ' ') + 1;
        name[-1] = '\0';
        *strchr(name, ' ') = '\0';

        vcd_define_variable(type, atoi(width), atoi(id), name);
    }
    else if (!strncmp(line, VCD_END_DEFINITIONS, sizeof(VCD_END_DEFINITIONS) - 1)) {
        return 1;
    }
    return 0;
}


int process_data_dump(char *line)
{
    if (!strncmp(line, data_end_marker, strlen(data_end_marker) - 1)) {
        return 1;
    }
    if (line[0] == '#') {
        vcd_set_time(strtoull(line + 1, NULL, 10));
    }
    else if (line[0] == 'b') { // I'm not sure?
        char *id = strchr(line, ' ') + 1;
        id[-1] = '\0';
        vcd_update_value(atoi(id), line);
    }
    else if (strlen(line) > 0){
        int id = atoi(line + 1);
        line[1] = '\0';
        vcd_update_value(id, line);
    }

    return 0;
}


// Default implementations
void __attribute__((weak)) vcd_initialize(void) {}
void __attribute__((weak)) vcd_destroy(void) {}


// register functions are called before the data of their values is known or should be processed
// all strings should be copied, as they are not saved automatically
void __attribute__((weak)) vcd_define_variable(
    char    *type,
    int      width,
    int      id,
    char    *name
) {}

void __attribute__((weak)) vcd_define_name(char *name) {}
void __attribute__((weak)) vcd_define_min_time(uint64_t min_time) {}
void __attribute__((weak)) vcd_define_max_time(uint64_t max_time) {}
void __attribute__((weak)) vcd_define_max_seqn(int max_seqn) {}
void __attribute__((weak)) vcd_define_seqn(int seqn, char *name) {}

void __attribute__((weak)) vcd_end_of_definitions(void) {}

void __attribute__((weak)) vcd_set_time(uint64_t time) {}
void __attribute__((weak)) vcd_update_value(int id, char *value) {}