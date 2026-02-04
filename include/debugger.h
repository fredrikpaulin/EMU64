#ifndef DEBUGGER_H
#define DEBUGGER_H

#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"
#include "symbols.h"

#define MAX_BREAKPOINTS 64
#define MAX_WATCHPOINTS 64

typedef struct {
    uint16_t addr;
    bool enabled;
    int hit_count;
} Breakpoint;

typedef enum {
    WATCH_READ = 1,
    WATCH_WRITE = 2,
    WATCH_BOTH = 3
} WatchType;

typedef struct {
    uint16_t addr;
    WatchType type;
    bool enabled;
    int hit_count;
} Watchpoint;

typedef struct {
    CPU *cpu;
    Symbols *symbols;

    Breakpoint breakpoints[MAX_BREAKPOINTS];
    int num_breakpoints;

    Watchpoint watchpoints[MAX_WATCHPOINTS];
    int num_watchpoints;

    /* Last watchpoint triggered */
    int last_watch_idx;
    uint8_t last_watch_val;
} Debugger;

void dbg_init(Debugger *dbg, CPU *cpu, Symbols *symbols);

/* Breakpoints */
int dbg_add_breakpoint(Debugger *dbg, uint16_t addr);
bool dbg_remove_breakpoint(Debugger *dbg, uint16_t addr);
void dbg_clear_breakpoints(Debugger *dbg);
bool dbg_check_breakpoint(Debugger *dbg, uint16_t addr);

/* Watchpoints */
int dbg_add_watchpoint(Debugger *dbg, uint16_t addr, WatchType type);
bool dbg_remove_watchpoint(Debugger *dbg, uint16_t addr);
void dbg_clear_watchpoints(Debugger *dbg);
bool dbg_check_watchpoint_read(Debugger *dbg, uint16_t addr);
bool dbg_check_watchpoint_write(Debugger *dbg, uint16_t addr, uint8_t val);

/* Execution control */
void dbg_step(Debugger *dbg);
void dbg_step_over(Debugger *dbg);
void dbg_finish(Debugger *dbg);
void dbg_run(Debugger *dbg);

/* Display */
void dbg_print_regs(Debugger *dbg, char *buf, size_t bufsize);
void dbg_print_disasm(Debugger *dbg, uint16_t addr, int count, char *buf, size_t bufsize);
void dbg_print_mem(Debugger *dbg, uint16_t addr, int count, char *buf, size_t bufsize);

#endif
