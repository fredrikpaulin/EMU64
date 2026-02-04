#ifndef KERNAL_H
#define KERNAL_H

#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"
#include "memory.h"

#define OUTPUT_BUF_SIZE 4096
#define INPUT_BUF_SIZE 256

/* KERNAL routine addresses */
#define KERNAL_CHROUT  0xFFD2
#define KERNAL_GETIN   0xFFE4
#define KERNAL_CHRIN   0xFFCF
#define KERNAL_PLOT    0xFFF0
#define KERNAL_SETLFS  0xFFBA
#define KERNAL_SETNAM  0xFFBD
#define KERNAL_OPEN    0xFFC0
#define KERNAL_CLOSE   0xFFC3
#define KERNAL_CHKIN   0xFFC6
#define KERNAL_CHKOUT  0xFFC9
#define KERNAL_CLRCHN  0xFFCC
#define KERNAL_LOAD    0xFFD5
#define KERNAL_SAVE    0xFFD8
#define KERNAL_STOP    0xFFE1
#define KERNAL_CLALL   0xFFE7
#define KERNAL_READST  0xFFB7

typedef struct {
    Memory *mem;

    /* Output capture buffer */
    char output[OUTPUT_BUF_SIZE];
    int output_len;
    bool echo_output;

    /* Keyboard input buffer */
    char input[INPUT_BUF_SIZE];
    int input_pos;
    int input_len;

    /* File I/O state */
    char filename[256];         /* Current filename (ASCII converted) */
    uint8_t filename_len;       /* Filename length */
    uint8_t current_device;     /* Device number (8 = disk) */
    uint8_t secondary_addr;     /* Secondary address (0=LOAD, 1=SAVE) */
    uint8_t status;             /* Status byte for READST */
} Kernal;

void kernal_init(Kernal *k, Memory *mem);
void kernal_reset(Kernal *k);

/* Trap handler for KERNAL calls */
bool kernal_trap(CPU *cpu, uint16_t addr);

/* Access to kernal state (set via cpu userdata) */
void kernal_set_global(Kernal *k);
Kernal *kernal_get_global(void);

/* Input injection */
void kernal_inject_input(Kernal *k, const char *str);

/* Output access */
const char *kernal_get_output(Kernal *k);
void kernal_clear_output(Kernal *k);

/* PETSCII conversion */
char petscii_to_ascii(uint8_t c);
char screen_to_ascii(uint8_t c);

#endif
