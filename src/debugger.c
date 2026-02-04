#include <stdio.h>
#include <string.h>
#include "debugger.h"
#include "cia.h"
#include "vic.h"

/* Update CIA/VIC timers and IRQ/NMI lines after instruction execution */
static void update_chip_state(CPU *cpu, int cycles) {
    Memory *mem = cpu->mem;

    /* Update CIA timers */
    cia_update(&mem->cia1, cycles);
    cia_update(&mem->cia2, cycles);

    /* Update VIC raster counter */
    vic_update(&mem->vic, cpu->cycles);

    /* Combine IRQ sources: CIA1 and VIC */
    cpu->irq_pending = mem->cia1.irq_pending || mem->vic.irq_pending;
    cpu->nmi_pending = mem->cia2.irq_pending;

    /* Reset NMI edge when line goes low */
    if (!cpu->nmi_pending) cpu->nmi_edge = false;
}

void dbg_init(Debugger *dbg, CPU *cpu, Symbols *symbols) {
    dbg->cpu = cpu;
    dbg->symbols = symbols;
    dbg->num_breakpoints = 0;
    dbg->num_watchpoints = 0;
    dbg->last_watch_idx = -1;
    dbg->last_watch_val = 0;
}

int dbg_add_breakpoint(Debugger *dbg, uint16_t addr) {
    /* Check if already exists */
    for (int i = 0; i < dbg->num_breakpoints; i++) {
        if (dbg->breakpoints[i].addr == addr) {
            dbg->breakpoints[i].enabled = true;
            return i;
        }
    }

    if (dbg->num_breakpoints >= MAX_BREAKPOINTS) return -1;

    int idx = dbg->num_breakpoints++;
    dbg->breakpoints[idx].addr = addr;
    dbg->breakpoints[idx].enabled = true;
    dbg->breakpoints[idx].hit_count = 0;
    return idx;
}

bool dbg_remove_breakpoint(Debugger *dbg, uint16_t addr) {
    for (int i = 0; i < dbg->num_breakpoints; i++) {
        if (dbg->breakpoints[i].addr == addr) {
            /* Shift remaining */
            for (int j = i; j < dbg->num_breakpoints - 1; j++) {
                dbg->breakpoints[j] = dbg->breakpoints[j + 1];
            }
            dbg->num_breakpoints--;
            return true;
        }
    }
    return false;
}

void dbg_clear_breakpoints(Debugger *dbg) {
    dbg->num_breakpoints = 0;
}

bool dbg_check_breakpoint(Debugger *dbg, uint16_t addr) {
    for (int i = 0; i < dbg->num_breakpoints; i++) {
        if (dbg->breakpoints[i].enabled && dbg->breakpoints[i].addr == addr) {
            dbg->breakpoints[i].hit_count++;
            return true;
        }
    }
    return false;
}

int dbg_add_watchpoint(Debugger *dbg, uint16_t addr, WatchType type) {
    if (dbg->num_watchpoints >= MAX_WATCHPOINTS) return -1;

    int idx = dbg->num_watchpoints++;
    dbg->watchpoints[idx].addr = addr;
    dbg->watchpoints[idx].type = type;
    dbg->watchpoints[idx].enabled = true;
    dbg->watchpoints[idx].hit_count = 0;
    return idx;
}

bool dbg_remove_watchpoint(Debugger *dbg, uint16_t addr) {
    for (int i = 0; i < dbg->num_watchpoints; i++) {
        if (dbg->watchpoints[i].addr == addr) {
            for (int j = i; j < dbg->num_watchpoints - 1; j++) {
                dbg->watchpoints[j] = dbg->watchpoints[j + 1];
            }
            dbg->num_watchpoints--;
            return true;
        }
    }
    return false;
}

void dbg_clear_watchpoints(Debugger *dbg) {
    dbg->num_watchpoints = 0;
}

bool dbg_check_watchpoint_read(Debugger *dbg, uint16_t addr) {
    for (int i = 0; i < dbg->num_watchpoints; i++) {
        if (dbg->watchpoints[i].enabled &&
            dbg->watchpoints[i].addr == addr &&
            (dbg->watchpoints[i].type & WATCH_READ)) {
            dbg->watchpoints[i].hit_count++;
            dbg->last_watch_idx = i;
            return true;
        }
    }
    return false;
}

bool dbg_check_watchpoint_write(Debugger *dbg, uint16_t addr, uint8_t val) {
    for (int i = 0; i < dbg->num_watchpoints; i++) {
        if (dbg->watchpoints[i].enabled &&
            dbg->watchpoints[i].addr == addr &&
            (dbg->watchpoints[i].type & WATCH_WRITE)) {
            dbg->watchpoints[i].hit_count++;
            dbg->last_watch_idx = i;
            dbg->last_watch_val = val;
            return true;
        }
    }
    return false;
}

void dbg_step(Debugger *dbg) {
    int cycles = cpu_step(dbg->cpu);
    update_chip_state(dbg->cpu, cycles);
}

void dbg_step_over(Debugger *dbg) {
    uint8_t opcode = mem_read(dbg->cpu->mem, dbg->cpu->pc);

    /* JSR = 0x20 */
    if (opcode == 0x20) {
        /* Set temporary breakpoint after JSR */
        uint16_t ret_addr = dbg->cpu->pc + 3;
        int bp = dbg_add_breakpoint(dbg, ret_addr);

        dbg->cpu->running = true;
        dbg->cpu->stop_reason = STOP_NONE;

        while (dbg->cpu->running) {
            int cycles = cpu_step(dbg->cpu);
            update_chip_state(dbg->cpu, cycles);
            if (dbg_check_breakpoint(dbg, dbg->cpu->pc)) {
                dbg->cpu->stop_reason = STOP_BREAKPOINT;
                dbg->cpu->running = false;
            }
        }

        /* Remove temporary breakpoint */
        if (bp >= 0) dbg_remove_breakpoint(dbg, ret_addr);
    } else {
        int cycles = cpu_step(dbg->cpu);
        update_chip_state(dbg->cpu, cycles);
    }
}

void dbg_finish(Debugger *dbg) {
    dbg->cpu->finishing = true;
    dbg->cpu->finish_depth = dbg->cpu->jsr_depth - 1;
    dbg_run(dbg);
    dbg->cpu->finishing = false;
}

void dbg_run(Debugger *dbg) {
    dbg->cpu->running = true;
    dbg->cpu->stop_reason = STOP_NONE;

    while (dbg->cpu->running) {
        /* Check breakpoint before executing */
        if (dbg_check_breakpoint(dbg, dbg->cpu->pc)) {
            dbg->cpu->stop_reason = STOP_BREAKPOINT;
            dbg->cpu->stop_addr = dbg->cpu->pc;
            dbg->cpu->running = false;
            break;
        }

        int cycles = cpu_step(dbg->cpu);
        update_chip_state(dbg->cpu, cycles);
    }
}

void dbg_print_regs(Debugger *dbg, char *buf, size_t bufsize) {
    CPU *cpu = dbg->cpu;
    snprintf(buf, bufsize,
        "PC=%04X A=%02X X=%02X Y=%02X SP=%02X P=%02X [%c%c%c%c%c%c%c%c]",
        cpu->pc, cpu->a, cpu->x, cpu->y, cpu->sp, cpu->p,
        cpu_flag(cpu, FLAG_N) ? 'N' : '-',
        cpu_flag(cpu, FLAG_V) ? 'V' : '-',
        cpu_flag(cpu, FLAG_U) ? 'U' : '-',
        cpu_flag(cpu, FLAG_B) ? 'B' : '-',
        cpu_flag(cpu, FLAG_D) ? 'D' : '-',
        cpu_flag(cpu, FLAG_I) ? 'I' : '-',
        cpu_flag(cpu, FLAG_Z) ? 'Z' : '-',
        cpu_flag(cpu, FLAG_C) ? 'C' : '-');
}

void dbg_print_disasm(Debugger *dbg, uint16_t addr, int count, char *buf, size_t bufsize) {
    char *p = buf;
    size_t remaining = bufsize;

    for (int i = 0; i < count && remaining > 1; i++) {
        char instr[64];
        int len = cpu_disasm(dbg->cpu->mem, addr, instr, sizeof(instr));

        /* Check for symbol */
        const char *sym = NULL;
        if (dbg->symbols) {
            sym = sym_by_addr(dbg->symbols, addr);
        }

        int written;
        if (sym) {
            written = snprintf(p, remaining, "%04X  %-12s ; %s\n", addr, instr, sym);
        } else {
            written = snprintf(p, remaining, "%04X  %s\n", addr, instr);
        }

        if (written > 0 && (size_t)written < remaining) {
            p += written;
            remaining -= written;
        }
        addr += len;
    }
}

void dbg_print_mem(Debugger *dbg, uint16_t addr, int count, char *buf, size_t bufsize) {
    char *p = buf;
    size_t remaining = bufsize;

    for (int i = 0; i < count && remaining > 1; i += 16) {
        int written = snprintf(p, remaining, "%04X: ", addr);
        if (written > 0 && (size_t)written < remaining) {
            p += written;
            remaining -= written;
        }

        /* Hex bytes */
        for (int j = 0; j < 16 && (i + j) < count; j++) {
            written = snprintf(p, remaining, "%02X ", mem_read(dbg->cpu->mem, addr + j));
            if (written > 0 && (size_t)written < remaining) {
                p += written;
                remaining -= written;
            }
        }

        /* ASCII */
        written = snprintf(p, remaining, " ");
        if (written > 0 && (size_t)written < remaining) {
            p += written;
            remaining -= written;
        }

        for (int j = 0; j < 16 && (i + j) < count; j++) {
            uint8_t c = mem_read(dbg->cpu->mem, addr + j);
            char ch = (c >= 32 && c < 127) ? c : '.';
            written = snprintf(p, remaining, "%c", ch);
            if (written > 0 && (size_t)written < remaining) {
                p += written;
                remaining -= written;
            }
        }

        written = snprintf(p, remaining, "\n");
        if (written > 0 && (size_t)written < remaining) {
            p += written;
            remaining -= written;
        }

        addr += 16;
    }
}
