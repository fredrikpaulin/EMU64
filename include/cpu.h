#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>
#include "memory.h"

/* Status flags */
#define FLAG_C 0x01  /* Carry */
#define FLAG_Z 0x02  /* Zero */
#define FLAG_I 0x04  /* Interrupt disable */
#define FLAG_D 0x08  /* Decimal mode */
#define FLAG_B 0x10  /* Break */
#define FLAG_U 0x20  /* Unused (always 1) */
#define FLAG_V 0x40  /* Overflow */
#define FLAG_N 0x80  /* Negative */

/* Vectors */
#define VEC_NMI   0xFFFA
#define VEC_RESET 0xFFFC
#define VEC_IRQ   0xFFFE

/* Stop reasons */
typedef enum {
    STOP_NONE = 0,
    STOP_BRK,
    STOP_BREAKPOINT,
    STOP_WATCHPOINT,
    STOP_KERNAL_TRAP,
    STOP_INVALID_OPCODE,
    STOP_STEP,
    STOP_FINISH
} StopReason;

typedef struct CPU CPU;

/* KERNAL trap callback: returns true if handled */
typedef bool (*KernalTrapFn)(CPU *cpu, uint16_t addr);

struct CPU {
    /* Registers */
    uint8_t a, x, y, sp, p;
    uint16_t pc;

    /* Memory */
    Memory *mem;

    /* Cycle counter */
    uint64_t cycles;

    /* Execution state */
    bool running;
    StopReason stop_reason;
    uint16_t stop_addr;

    /* JSR depth tracking for 'finish' */
    int jsr_depth;
    int finish_depth;
    bool finishing;

    /* KERNAL trap */
    KernalTrapFn kernal_trap;

    /* External interrupt lines */
    bool irq_pending;   /* IRQ line state (active high) */
    bool nmi_pending;   /* NMI line state (active high) */
    bool nmi_edge;      /* NMI edge detection (triggered on 0->1) */
};

void cpu_init(CPU *cpu, Memory *mem);
void cpu_reset(CPU *cpu);
void cpu_set_kernal_trap(CPU *cpu, KernalTrapFn fn);

/* Execute one instruction, returns cycles used */
int cpu_step(CPU *cpu);

/* Run until stop condition */
void cpu_run(CPU *cpu);

/* Flag helpers */
static inline bool cpu_flag(CPU *cpu, uint8_t f) { return (cpu->p & f) != 0; }
static inline void cpu_set_flag(CPU *cpu, uint8_t f, bool v) {
    if (v) cpu->p |= f; else cpu->p &= ~f;
}

/* Disassembly */
int cpu_disasm(Memory *mem, uint16_t addr, char *buf, size_t bufsize);
const char *cpu_opcode_name(uint8_t opcode);

#endif
