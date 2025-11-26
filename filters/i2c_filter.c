//
// This file is distributed for free under the MIT license
// Use it however you see fit
//
// This is mostly experimental, so I won't show address and data phases as different
// It doesn't use traces_gtkwave.h, because it only provides one trace
//
//
// Note: $finish is output by default in main, specifically traces_gtkwave.c does that
// it's a safe default thing to do, so it will probably stay that way
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdlib.h>

#include "vcd_reader.h"
#include "colors_gtkwave.h"


// the output text, I use the I2C standard notation
// dynamic memory allocation is expensive, so instead I'll just bloat my executable a little
#define FILTER_FOR "i2c"

static const char *const VALUE_UPDATE_FORMAT = "#%" PRIu64 " ?" GTKWAVE_DARKBLUE "?%s\n";
static const char *const IDLE_BUS_FORMAT     = "#%" PRIu64 " %s\n";

static const char *const I2C_SCL            = "scl";
static const char *const I2C_SDA            = "sda";

static const char *const I2C_IDLE           = "";
static const char *const I2C_START          = "S";
static const char *const I2C_REPEATED_START = "Sr";
static const char *const I2C_STOP           = "P";
static const char *const I2C_ACK            = "A";
static const char *const I2C_NACK           = "N";

static const char *const I2C_BYTE_UNDEFINED = "0xXX";
static const char *const I2C_BIT_UNDEFINED  = "X";

static const char *const I2C_BYTE[] = {
        "0x00", "0x01", "0x02", "0x03", "0x04", "0x05", "0x06", "0x07", "0x08", "0x09",
        "0x0A", "0x0B", "0x0C", "0x0D", "0x0E", "0x0F", "0x10", "0x11", "0x12", "0x13",
        "0x14", "0x15", "0x16", "0x17", "0x18", "0x19", "0x1A", "0x1B", "0x1C", "0x1D",
        "0x1E", "0x1F", "0x20", "0x21", "0x22", "0x23", "0x24", "0x25", "0x26", "0x27",
        "0x28", "0x29", "0x2A", "0x2B", "0x2C", "0x2D", "0x2E", "0x2F", "0x30", "0x31",
        "0x32", "0x33", "0x34", "0x35", "0x36", "0x37", "0x38", "0x39", "0x3A", "0x3B",
        "0x3C", "0x3D", "0x3E", "0x3F", "0x40", "0x41", "0x42", "0x43", "0x44", "0x45",
        "0x46", "0x47", "0x48", "0x49", "0x4A", "0x4B", "0x4C", "0x4D", "0x4E", "0x4F",
        "0x50", "0x51", "0x52", "0x53", "0x54", "0x55", "0x56", "0x57", "0x58", "0x59",
        "0x5A", "0x5B", "0x5C", "0x5D", "0x5E", "0x5F", "0x60", "0x61", "0x62", "0x63",
        "0x64", "0x65", "0x66", "0x67", "0x68", "0x69", "0x6A", "0x6B", "0x6C", "0x6D",
        "0x6E", "0x6F", "0x70", "0x71", "0x72", "0x73", "0x74", "0x75", "0x76", "0x77",
        "0x78", "0x79", "0x7A", "0x7B", "0x7C", "0x7D", "0x7E", "0x7F", "0x80", "0x81",
        "0x82", "0x83", "0x84", "0x85", "0x86", "0x87", "0x88", "0x89", "0x8A", "0x8B",
        "0x8C", "0x8D", "0x8E", "0x8F", "0x90", "0x91", "0x92", "0x93", "0x94", "0x95",
        "0x96", "0x97", "0x98", "0x99", "0x9A", "0x9B", "0x9C", "0x9D", "0x9E", "0x9F",
        "0xA0", "0xA1", "0xA2", "0xA3", "0xA4", "0xA5", "0xA6", "0xA7", "0xA8", "0xA9",
        "0xAA", "0xAB", "0xAC", "0xAD", "0xAE", "0xAF", "0xB0", "0xB1", "0xB2", "0xB3",
        "0xB4", "0xB5", "0xB6", "0xB7", "0xB8", "0xB9", "0xBA", "0xBB", "0xBC", "0xBD",
        "0xBE", "0xBF", "0xC0", "0xC1", "0xC2", "0xC3", "0xC4", "0xC5", "0xC6", "0xC7",
        "0xC8", "0xC9", "0xCA", "0xCB", "0xCC", "0xCD", "0xCE", "0xCF", "0xD0", "0xD1",
        "0xD2", "0xD3", "0xD4", "0xD5", "0xD6", "0xD7", "0xD8", "0xD9", "0xDA", "0xDB",
        "0xDC", "0xDD", "0xDE", "0xDF", "0xE0", "0xE1", "0xE2", "0xE3", "0xE4", "0xE5",
        "0xE6", "0xE7", "0xE8", "0xE9", "0xEA", "0xEB", "0xEC", "0xED", "0xEE", "0xEF",
        "0xF0", "0xF1", "0xF2", "0xF3", "0xF4", "0xF5", "0xF6", "0xF7", "0xF8", "0xF9",
        "0xFA", "0xFB", "0xFC", "0xFD", "0xFE", "0xFF"
};

static int error_ocurred = 0;
static int scl_id = -1;
static int sda_id = -1;

void vcd_define_max_seqn(int max_seqn)
{
        // we won't find both scl and sda in this case
        error_ocurred |= max_seqn < 2;
}


void vcd_define_variable(
    char    *type,
    int      width,
    int      id,
    char    *name
)
{
        char *ptr = name;
        while (*ptr) {
                *ptr = tolower(*ptr);
                ptr++;
        }

        if (strstr(name, I2C_SCL)) {
                scl_id = id;
                error_ocurred |= width != 1;
        }
        else if (strstr(name, I2C_SDA)) {
                sda_id = id;
                error_ocurred |= width != 1;
        }
}

void vcd_end_of_definitions(void)
{
        error_ocurred |= (scl_id < 0) || (sda_id < 0);

        printf("$name " FILTER_FOR "\n");
        if (error_ocurred) {
                printf("$finish\n");
                exit(1);
        }
        printf("#0\n");
}

static uint64_t current_time = 0ull;

void vcd_set_time(uint64_t time)
{
        // this might warrant moving it somewhere
        // it looks like a boilerplate code?
        current_time = time;
}


// Variables for decoding the protocol
static const char *bus_state = I2C_IDLE;

static uint64_t previous_scl_negedge = 0ull;

static char          shift_reg_active = 0;
static uint64_t      shift_reg_start_time = 0;
static unsigned char sda_shift_reg = 0;
static unsigned char shift_counter = 0;
static char          shift_reg_unknown = 0;

signed char scl_value = 'z';
signed char sda_value = 'z';

static void sda_update(char value);
static void scl_update(char value);

void vcd_update_value(int id, char *value)
{
        if (id == scl_id)      scl_update(*value);
        else if (id == sda_id) sda_update(*value);
}


static void sda_update(char value)
{
        char sda_negedge = sda_value == '1' && value == '0';
        char sda_posedge = sda_value == '0' && value == '1';
        sda_value = value;

        if (sda_negedge && scl_value == '1') {
                if (bus_state != I2C_IDLE) {
                        bus_state = I2C_REPEATED_START;
                        printf(VALUE_UPDATE_FORMAT, previous_scl_negedge, bus_state);
                }
                else {
                        bus_state = I2C_START;
                        printf(VALUE_UPDATE_FORMAT, current_time, bus_state);
                }

        }
        else if (sda_posedge && scl_value == '1') {
                bus_state = I2C_IDLE;

                printf(VALUE_UPDATE_FORMAT, previous_scl_negedge, I2C_STOP);
                printf(IDLE_BUS_FORMAT, current_time, bus_state);
        }
}

static void scl_update(char value)
{
        char scl_negedge = scl_value == '1' && value == '0';
        char scl_posedge = scl_value == '0' && value == '1';
        scl_value = value;

        if (scl_negedge) previous_scl_negedge = current_time;
        if (scl_negedge && bus_state == I2C_REPEATED_START) {
                bus_state = I2C_START; // fix to properly display Sr
                shift_reg_active = 0;
                return;
        }
        if (!scl_posedge) return;


        // I only proccess posedges
        if (
            bus_state == I2C_START
         || bus_state == I2C_ACK   || bus_state == I2C_NACK
         || bus_state == I2C_BIT_UNDEFINED
        ) {
                if (!shift_reg_active) {
                        shift_reg_active = 1;
                        shift_counter = 0;
                        sda_shift_reg = 0u;
                        shift_reg_start_time = previous_scl_negedge;
                }


                char sda_bit = sda_value == '1';
                shift_reg_unknown |= sda_value != '0' && sda_value != '1';
                sda_shift_reg = (sda_shift_reg << 1) | sda_bit;
                shift_counter++;

                if (shift_counter == 8) {
                        if (shift_reg_unknown) bus_state = I2C_BYTE_UNDEFINED;
                        else                   bus_state = I2C_BYTE[sda_shift_reg];

                        printf(VALUE_UPDATE_FORMAT, shift_reg_start_time, bus_state);
                }
        }
        else if (
                bus_state != I2C_STOP && bus_state != I2C_IDLE
        ) {
                shift_reg_active = 0;

                if (sda_value == '1')      bus_state = I2C_NACK;
                else if (sda_value == '0') bus_state = I2C_ACK;
                else                       bus_state = I2C_BIT_UNDEFINED;

                printf(VALUE_UPDATE_FORMAT, previous_scl_negedge, bus_state);
        }
}