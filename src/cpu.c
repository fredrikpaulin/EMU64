#include <stdio.h>
#include <string.h>
#include "cpu.h"

/* Addressing modes */
typedef enum {
    IMP, ACC, IMM, ZP, ZPX, ZPY, ABS, ABX, ABY, IND, IZX, IZY, REL
} AddrMode;

/* Opcode info */
typedef struct {
    const char *name;
    AddrMode mode;
    uint8_t cycles;
    bool illegal;
} OpcodeInfo;

static const OpcodeInfo opcodes[256] = {
    /* 0x00 */ {"BRK", IMP, 7, 0}, {"ORA", IZX, 6, 0}, {"???", IMP, 2, 1}, {"SLO", IZX, 8, 1},
    /* 0x04 */ {"NOP", ZP,  3, 1}, {"ORA", ZP,  3, 0}, {"ASL", ZP,  5, 0}, {"SLO", ZP,  5, 1},
    /* 0x08 */ {"PHP", IMP, 3, 0}, {"ORA", IMM, 2, 0}, {"ASL", ACC, 2, 0}, {"???", IMP, 2, 1},
    /* 0x0C */ {"NOP", ABS, 4, 1}, {"ORA", ABS, 4, 0}, {"ASL", ABS, 6, 0}, {"SLO", ABS, 6, 1},
    /* 0x10 */ {"BPL", REL, 2, 0}, {"ORA", IZY, 5, 0}, {"???", IMP, 2, 1}, {"SLO", IZY, 8, 1},
    /* 0x14 */ {"NOP", ZPX, 4, 1}, {"ORA", ZPX, 4, 0}, {"ASL", ZPX, 6, 0}, {"SLO", ZPX, 6, 1},
    /* 0x18 */ {"CLC", IMP, 2, 0}, {"ORA", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"SLO", ABY, 7, 1},
    /* 0x1C */ {"NOP", ABX, 4, 1}, {"ORA", ABX, 4, 0}, {"ASL", ABX, 7, 0}, {"SLO", ABX, 7, 1},
    /* 0x20 */ {"JSR", ABS, 6, 0}, {"AND", IZX, 6, 0}, {"???", IMP, 2, 1}, {"RLA", IZX, 8, 1},
    /* 0x24 */ {"BIT", ZP,  3, 0}, {"AND", ZP,  3, 0}, {"ROL", ZP,  5, 0}, {"RLA", ZP,  5, 1},
    /* 0x28 */ {"PLP", IMP, 4, 0}, {"AND", IMM, 2, 0}, {"ROL", ACC, 2, 0}, {"???", IMP, 2, 1},
    /* 0x2C */ {"BIT", ABS, 4, 0}, {"AND", ABS, 4, 0}, {"ROL", ABS, 6, 0}, {"RLA", ABS, 6, 1},
    /* 0x30 */ {"BMI", REL, 2, 0}, {"AND", IZY, 5, 0}, {"???", IMP, 2, 1}, {"RLA", IZY, 8, 1},
    /* 0x34 */ {"NOP", ZPX, 4, 1}, {"AND", ZPX, 4, 0}, {"ROL", ZPX, 6, 0}, {"RLA", ZPX, 6, 1},
    /* 0x38 */ {"SEC", IMP, 2, 0}, {"AND", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"RLA", ABY, 7, 1},
    /* 0x3C */ {"NOP", ABX, 4, 1}, {"AND", ABX, 4, 0}, {"ROL", ABX, 7, 0}, {"RLA", ABX, 7, 1},
    /* 0x40 */ {"RTI", IMP, 6, 0}, {"EOR", IZX, 6, 0}, {"???", IMP, 2, 1}, {"SRE", IZX, 8, 1},
    /* 0x44 */ {"NOP", ZP,  3, 1}, {"EOR", ZP,  3, 0}, {"LSR", ZP,  5, 0}, {"SRE", ZP,  5, 1},
    /* 0x48 */ {"PHA", IMP, 3, 0}, {"EOR", IMM, 2, 0}, {"LSR", ACC, 2, 0}, {"???", IMP, 2, 1},
    /* 0x4C */ {"JMP", ABS, 3, 0}, {"EOR", ABS, 4, 0}, {"LSR", ABS, 6, 0}, {"SRE", ABS, 6, 1},
    /* 0x50 */ {"BVC", REL, 2, 0}, {"EOR", IZY, 5, 0}, {"???", IMP, 2, 1}, {"SRE", IZY, 8, 1},
    /* 0x54 */ {"NOP", ZPX, 4, 1}, {"EOR", ZPX, 4, 0}, {"LSR", ZPX, 6, 0}, {"SRE", ZPX, 6, 1},
    /* 0x58 */ {"CLI", IMP, 2, 0}, {"EOR", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"SRE", ABY, 7, 1},
    /* 0x5C */ {"NOP", ABX, 4, 1}, {"EOR", ABX, 4, 0}, {"LSR", ABX, 7, 0}, {"SRE", ABX, 7, 1},
    /* 0x60 */ {"RTS", IMP, 6, 0}, {"ADC", IZX, 6, 0}, {"???", IMP, 2, 1}, {"RRA", IZX, 8, 1},
    /* 0x64 */ {"NOP", ZP,  3, 1}, {"ADC", ZP,  3, 0}, {"ROR", ZP,  5, 0}, {"RRA", ZP,  5, 1},
    /* 0x68 */ {"PLA", IMP, 4, 0}, {"ADC", IMM, 2, 0}, {"ROR", ACC, 2, 0}, {"???", IMP, 2, 1},
    /* 0x6C */ {"JMP", IND, 5, 0}, {"ADC", ABS, 4, 0}, {"ROR", ABS, 6, 0}, {"RRA", ABS, 6, 1},
    /* 0x70 */ {"BVS", REL, 2, 0}, {"ADC", IZY, 5, 0}, {"???", IMP, 2, 1}, {"RRA", IZY, 8, 1},
    /* 0x74 */ {"NOP", ZPX, 4, 1}, {"ADC", ZPX, 4, 0}, {"ROR", ZPX, 6, 0}, {"RRA", ZPX, 6, 1},
    /* 0x78 */ {"SEI", IMP, 2, 0}, {"ADC", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"RRA", ABY, 7, 1},
    /* 0x7C */ {"NOP", ABX, 4, 1}, {"ADC", ABX, 4, 0}, {"ROR", ABX, 7, 0}, {"RRA", ABX, 7, 1},
    /* 0x80 */ {"NOP", IMM, 2, 1}, {"STA", IZX, 6, 0}, {"NOP", IMM, 2, 1}, {"SAX", IZX, 6, 1},
    /* 0x84 */ {"STY", ZP,  3, 0}, {"STA", ZP,  3, 0}, {"STX", ZP,  3, 0}, {"SAX", ZP,  3, 1},
    /* 0x88 */ {"DEY", IMP, 2, 0}, {"NOP", IMM, 2, 1}, {"TXA", IMP, 2, 0}, {"???", IMP, 2, 1},
    /* 0x8C */ {"STY", ABS, 4, 0}, {"STA", ABS, 4, 0}, {"STX", ABS, 4, 0}, {"SAX", ABS, 4, 1},
    /* 0x90 */ {"BCC", REL, 2, 0}, {"STA", IZY, 6, 0}, {"???", IMP, 2, 1}, {"???", IMP, 6, 1},
    /* 0x94 */ {"STY", ZPX, 4, 0}, {"STA", ZPX, 4, 0}, {"STX", ZPY, 4, 0}, {"SAX", ZPY, 4, 1},
    /* 0x98 */ {"TYA", IMP, 2, 0}, {"STA", ABY, 5, 0}, {"TXS", IMP, 2, 0}, {"???", IMP, 5, 1},
    /* 0x9C */ {"???", ABX, 5, 1}, {"STA", ABX, 5, 0}, {"???", ABY, 5, 1}, {"???", IMP, 5, 1},
    /* 0xA0 */ {"LDY", IMM, 2, 0}, {"LDA", IZX, 6, 0}, {"LDX", IMM, 2, 0}, {"LAX", IZX, 6, 1},
    /* 0xA4 */ {"LDY", ZP,  3, 0}, {"LDA", ZP,  3, 0}, {"LDX", ZP,  3, 0}, {"LAX", ZP,  3, 1},
    /* 0xA8 */ {"TAY", IMP, 2, 0}, {"LDA", IMM, 2, 0}, {"TAX", IMP, 2, 0}, {"???", IMP, 2, 1},
    /* 0xAC */ {"LDY", ABS, 4, 0}, {"LDA", ABS, 4, 0}, {"LDX", ABS, 4, 0}, {"LAX", ABS, 4, 1},
    /* 0xB0 */ {"BCS", REL, 2, 0}, {"LDA", IZY, 5, 0}, {"???", IMP, 2, 1}, {"LAX", IZY, 5, 1},
    /* 0xB4 */ {"LDY", ZPX, 4, 0}, {"LDA", ZPX, 4, 0}, {"LDX", ZPY, 4, 0}, {"LAX", ZPY, 4, 1},
    /* 0xB8 */ {"CLV", IMP, 2, 0}, {"LDA", ABY, 4, 0}, {"TSX", IMP, 2, 0}, {"???", IMP, 4, 1},
    /* 0xBC */ {"LDY", ABX, 4, 0}, {"LDA", ABX, 4, 0}, {"LDX", ABY, 4, 0}, {"LAX", ABY, 4, 1},
    /* 0xC0 */ {"CPY", IMM, 2, 0}, {"CMP", IZX, 6, 0}, {"NOP", IMM, 2, 1}, {"DCP", IZX, 8, 1},
    /* 0xC4 */ {"CPY", ZP,  3, 0}, {"CMP", ZP,  3, 0}, {"DEC", ZP,  5, 0}, {"DCP", ZP,  5, 1},
    /* 0xC8 */ {"INY", IMP, 2, 0}, {"CMP", IMM, 2, 0}, {"DEX", IMP, 2, 0}, {"???", IMP, 2, 1},
    /* 0xCC */ {"CPY", ABS, 4, 0}, {"CMP", ABS, 4, 0}, {"DEC", ABS, 6, 0}, {"DCP", ABS, 6, 1},
    /* 0xD0 */ {"BNE", REL, 2, 0}, {"CMP", IZY, 5, 0}, {"???", IMP, 2, 1}, {"DCP", IZY, 8, 1},
    /* 0xD4 */ {"NOP", ZPX, 4, 1}, {"CMP", ZPX, 4, 0}, {"DEC", ZPX, 6, 0}, {"DCP", ZPX, 6, 1},
    /* 0xD8 */ {"CLD", IMP, 2, 0}, {"CMP", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"DCP", ABY, 7, 1},
    /* 0xDC */ {"NOP", ABX, 4, 1}, {"CMP", ABX, 4, 0}, {"DEC", ABX, 7, 0}, {"DCP", ABX, 7, 1},
    /* 0xE0 */ {"CPX", IMM, 2, 0}, {"SBC", IZX, 6, 0}, {"NOP", IMM, 2, 1}, {"ISC", IZX, 8, 1},
    /* 0xE4 */ {"CPX", ZP,  3, 0}, {"SBC", ZP,  3, 0}, {"INC", ZP,  5, 0}, {"ISC", ZP,  5, 1},
    /* 0xE8 */ {"INX", IMP, 2, 0}, {"SBC", IMM, 2, 0}, {"NOP", IMP, 2, 0}, {"SBC", IMM, 2, 1},
    /* 0xEC */ {"CPX", ABS, 4, 0}, {"SBC", ABS, 4, 0}, {"INC", ABS, 6, 0}, {"ISC", ABS, 6, 1},
    /* 0xF0 */ {"BEQ", REL, 2, 0}, {"SBC", IZY, 5, 0}, {"???", IMP, 2, 1}, {"ISC", IZY, 8, 1},
    /* 0xF4 */ {"NOP", ZPX, 4, 1}, {"SBC", ZPX, 4, 0}, {"INC", ZPX, 6, 0}, {"ISC", ZPX, 6, 1},
    /* 0xF8 */ {"SED", IMP, 2, 0}, {"SBC", ABY, 4, 0}, {"NOP", IMP, 2, 1}, {"ISC", ABY, 7, 1},
    /* 0xFC */ {"NOP", ABX, 4, 1}, {"SBC", ABX, 4, 0}, {"INC", ABX, 7, 0}, {"ISC", ABX, 7, 1},
};

void cpu_init(CPU *cpu, Memory *mem) {
    cpu->mem = mem;
    cpu->kernal_trap = NULL;
    cpu_reset(cpu);
}

void cpu_reset(CPU *cpu) {
    cpu->a = cpu->x = cpu->y = 0;
    cpu->sp = 0xFD;
    cpu->p = FLAG_U | FLAG_I;
    cpu->pc = mem_read16(cpu->mem, VEC_RESET);
    cpu->cycles = 0;
    cpu->running = false;
    cpu->stop_reason = STOP_NONE;
    cpu->jsr_depth = 0;
    cpu->finish_depth = -1;
    cpu->finishing = false;
    cpu->irq_pending = false;
    cpu->nmi_pending = false;
    cpu->nmi_edge = false;
}

void cpu_set_kernal_trap(CPU *cpu, KernalTrapFn fn) {
    cpu->kernal_trap = fn;
}

/* Stack operations */
static void push8(CPU *cpu, uint8_t val) {
    mem_write(cpu->mem, 0x0100 + cpu->sp--, val);
}

static uint8_t pull8(CPU *cpu) {
    return mem_read(cpu->mem, 0x0100 + ++cpu->sp);
}

static void push16(CPU *cpu, uint16_t val) {
    push8(cpu, val >> 8);
    push8(cpu, val & 0xFF);
}

static uint16_t pull16(CPU *cpu) {
    uint16_t lo = pull8(cpu);
    return lo | (pull8(cpu) << 8);
}

/* Flag helpers */
static void set_nz(CPU *cpu, uint8_t val) {
    cpu_set_flag(cpu, FLAG_Z, val == 0);
    cpu_set_flag(cpu, FLAG_N, val & 0x80);
}

/* Get effective address for addressing mode */
static uint16_t get_addr(CPU *cpu, AddrMode mode, bool *page_cross) {
    uint16_t addr = 0;
    *page_cross = false;

    switch (mode) {
        case IMM:
            addr = cpu->pc++;
            break;
        case ZP:
            addr = mem_read(cpu->mem, cpu->pc++);
            break;
        case ZPX:
            addr = (mem_read(cpu->mem, cpu->pc++) + cpu->x) & 0xFF;
            break;
        case ZPY:
            addr = (mem_read(cpu->mem, cpu->pc++) + cpu->y) & 0xFF;
            break;
        case ABS:
            addr = mem_read16(cpu->mem, cpu->pc);
            cpu->pc += 2;
            break;
        case ABX: {
            uint16_t base = mem_read16(cpu->mem, cpu->pc);
            cpu->pc += 2;
            addr = base + cpu->x;
            *page_cross = (base & 0xFF00) != (addr & 0xFF00);
            break;
        }
        case ABY: {
            uint16_t base = mem_read16(cpu->mem, cpu->pc);
            cpu->pc += 2;
            addr = base + cpu->y;
            *page_cross = (base & 0xFF00) != (addr & 0xFF00);
            break;
        }
        case IND: {
            uint16_t ptr = mem_read16(cpu->mem, cpu->pc);
            cpu->pc += 2;
            /* JMP indirect bug: wrap within page */
            uint16_t hi_addr = (ptr & 0xFF00) | ((ptr + 1) & 0x00FF);
            addr = mem_read(cpu->mem, ptr) | (mem_read(cpu->mem, hi_addr) << 8);
            break;
        }
        case IZX: {
            uint8_t zp = (mem_read(cpu->mem, cpu->pc++) + cpu->x) & 0xFF;
            addr = mem_read(cpu->mem, zp) | (mem_read(cpu->mem, (zp + 1) & 0xFF) << 8);
            break;
        }
        case IZY: {
            uint8_t zp = mem_read(cpu->mem, cpu->pc++);
            uint16_t base = mem_read(cpu->mem, zp) | (mem_read(cpu->mem, (zp + 1) & 0xFF) << 8);
            addr = base + cpu->y;
            *page_cross = (base & 0xFF00) != (addr & 0xFF00);
            break;
        }
        case REL: {
            int8_t offset = (int8_t)mem_read(cpu->mem, cpu->pc++);
            addr = cpu->pc + offset;
            *page_cross = (cpu->pc & 0xFF00) != (addr & 0xFF00);
            break;
        }
        default:
            break;
    }
    return addr;
}

/* Branch helper */
static int do_branch(CPU *cpu, bool cond) {
    bool page_cross;
    uint16_t addr = get_addr(cpu, REL, &page_cross);
    if (cond) {
        cpu->pc = addr;
        return 1 + (page_cross ? 1 : 0);
    }
    return 0;
}

/* ADC with decimal mode support */
static void do_adc(CPU *cpu, uint8_t val) {
    if (cpu_flag(cpu, FLAG_D)) {
        /* Decimal mode */
        int lo = (cpu->a & 0x0F) + (val & 0x0F) + (cpu_flag(cpu, FLAG_C) ? 1 : 0);
        int hi = (cpu->a >> 4) + (val >> 4);
        if (lo > 9) { lo -= 10; hi++; }
        cpu_set_flag(cpu, FLAG_Z, ((cpu->a + val + (cpu_flag(cpu, FLAG_C) ? 1 : 0)) & 0xFF) == 0);
        cpu_set_flag(cpu, FLAG_N, hi & 0x08);
        cpu_set_flag(cpu, FLAG_V, ((cpu->a ^ val) & 0x80) == 0 && ((cpu->a ^ (hi << 4)) & 0x80) != 0);
        if (hi > 9) hi -= 10, cpu_set_flag(cpu, FLAG_C, true);
        else cpu_set_flag(cpu, FLAG_C, false);
        cpu->a = (hi << 4) | (lo & 0x0F);
    } else {
        int sum = cpu->a + val + (cpu_flag(cpu, FLAG_C) ? 1 : 0);
        cpu_set_flag(cpu, FLAG_C, sum > 0xFF);
        cpu_set_flag(cpu, FLAG_V, ((cpu->a ^ sum) & (val ^ sum) & 0x80) != 0);
        cpu->a = sum & 0xFF;
        set_nz(cpu, cpu->a);
    }
}

/* SBC with decimal mode support */
static void do_sbc(CPU *cpu, uint8_t val) {
    if (cpu_flag(cpu, FLAG_D)) {
        int lo = (cpu->a & 0x0F) - (val & 0x0F) - (cpu_flag(cpu, FLAG_C) ? 0 : 1);
        int hi = (cpu->a >> 4) - (val >> 4);
        if (lo < 0) { lo += 10; hi--; }
        if (hi < 0) { hi += 10; cpu_set_flag(cpu, FLAG_C, false); }
        else cpu_set_flag(cpu, FLAG_C, true);
        int result = cpu->a - val - (cpu_flag(cpu, FLAG_C) ? 0 : 1);
        cpu_set_flag(cpu, FLAG_Z, (result & 0xFF) == 0);
        cpu_set_flag(cpu, FLAG_N, result & 0x80);
        cpu_set_flag(cpu, FLAG_V, ((cpu->a ^ val) & (cpu->a ^ result) & 0x80) != 0);
        cpu->a = (hi << 4) | (lo & 0x0F);
    } else {
        int diff = cpu->a - val - (cpu_flag(cpu, FLAG_C) ? 0 : 1);
        cpu_set_flag(cpu, FLAG_C, diff >= 0);
        cpu_set_flag(cpu, FLAG_V, ((cpu->a ^ diff) & ((255 - val) ^ diff) & 0x80) != 0);
        cpu->a = diff & 0xFF;
        set_nz(cpu, cpu->a);
    }
}

/* Compare helper */
static void do_cmp(CPU *cpu, uint8_t a, uint8_t b) {
    int diff = a - b;
    cpu_set_flag(cpu, FLAG_C, a >= b);
    cpu_set_flag(cpu, FLAG_Z, a == b);
    cpu_set_flag(cpu, FLAG_N, diff & 0x80);
}

int cpu_step(CPU *cpu) {
    /* Check for NMI (edge-triggered, non-maskable) */
    if (cpu->nmi_pending && !cpu->nmi_edge) {
        cpu->nmi_edge = true;
        push16(cpu, cpu->pc);
        push8(cpu, (cpu->p | FLAG_U) & ~FLAG_B);
        cpu->p |= FLAG_I;
        cpu->pc = mem_read16(cpu->mem, VEC_NMI);
        return 7;
    }

    /* Check for IRQ (level-triggered, maskable) */
    if (cpu->irq_pending && !(cpu->p & FLAG_I)) {
        push16(cpu, cpu->pc);
        push8(cpu, (cpu->p | FLAG_U) & ~FLAG_B);
        cpu->p |= FLAG_I;
        cpu->pc = mem_read16(cpu->mem, VEC_IRQ);
        return 7;
    }

    /* Check for KERNAL trap before fetching */
    if (cpu->kernal_trap && cpu->pc >= 0xFF00) {
        if (cpu->kernal_trap(cpu, cpu->pc)) {
            cpu->stop_reason = STOP_KERNAL_TRAP;
            return 0;
        }
    }

    uint8_t opcode = mem_read(cpu->mem, cpu->pc++);
    const OpcodeInfo *info = &opcodes[opcode];
    int cycles = info->cycles;
    bool page_cross = false;
    uint16_t addr;
    uint8_t val, tmp;

    switch (opcode) {
        /* LDA */
        case 0xA9: case 0xA5: case 0xB5: case 0xAD: case 0xBD: case 0xB9: case 0xA1: case 0xB1:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->a = mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->a);
            if (page_cross) cycles++;
            break;

        /* LDX */
        case 0xA2: case 0xA6: case 0xB6: case 0xAE: case 0xBE:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->x = mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->x);
            if (page_cross) cycles++;
            break;

        /* LDY */
        case 0xA0: case 0xA4: case 0xB4: case 0xAC: case 0xBC:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->y = mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->y);
            if (page_cross) cycles++;
            break;

        /* STA */
        case 0x85: case 0x95: case 0x8D: case 0x9D: case 0x99: case 0x81: case 0x91:
            addr = get_addr(cpu, info->mode, &page_cross);
            mem_write(cpu->mem, addr, cpu->a);
            break;

        /* STX */
        case 0x86: case 0x96: case 0x8E:
            addr = get_addr(cpu, info->mode, &page_cross);
            mem_write(cpu->mem, addr, cpu->x);
            break;

        /* STY */
        case 0x84: case 0x94: case 0x8C:
            addr = get_addr(cpu, info->mode, &page_cross);
            mem_write(cpu->mem, addr, cpu->y);
            break;

        /* TAX, TAY, TXA, TYA, TSX, TXS */
        case 0xAA: cpu->x = cpu->a; set_nz(cpu, cpu->x); break;
        case 0xA8: cpu->y = cpu->a; set_nz(cpu, cpu->y); break;
        case 0x8A: cpu->a = cpu->x; set_nz(cpu, cpu->a); break;
        case 0x98: cpu->a = cpu->y; set_nz(cpu, cpu->a); break;
        case 0xBA: cpu->x = cpu->sp; set_nz(cpu, cpu->x); break;
        case 0x9A: cpu->sp = cpu->x; break;

        /* PHA, PLA, PHP, PLP */
        case 0x48: push8(cpu, cpu->a); break;
        case 0x68: cpu->a = pull8(cpu); set_nz(cpu, cpu->a); break;
        case 0x08: push8(cpu, cpu->p | FLAG_B | FLAG_U); break;
        case 0x28: cpu->p = (pull8(cpu) & ~FLAG_B) | FLAG_U; break;

        /* AND */
        case 0x29: case 0x25: case 0x35: case 0x2D: case 0x3D: case 0x39: case 0x21: case 0x31:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->a &= mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->a);
            if (page_cross) cycles++;
            break;

        /* ORA */
        case 0x09: case 0x05: case 0x15: case 0x0D: case 0x1D: case 0x19: case 0x01: case 0x11:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->a |= mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->a);
            if (page_cross) cycles++;
            break;

        /* EOR */
        case 0x49: case 0x45: case 0x55: case 0x4D: case 0x5D: case 0x59: case 0x41: case 0x51:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->a ^= mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->a);
            if (page_cross) cycles++;
            break;

        /* BIT */
        case 0x24: case 0x2C:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            cpu_set_flag(cpu, FLAG_Z, (cpu->a & val) == 0);
            cpu_set_flag(cpu, FLAG_N, val & 0x80);
            cpu_set_flag(cpu, FLAG_V, val & 0x40);
            break;

        /* ADC */
        case 0x69: case 0x65: case 0x75: case 0x6D: case 0x7D: case 0x79: case 0x61: case 0x71:
            addr = get_addr(cpu, info->mode, &page_cross);
            do_adc(cpu, mem_read(cpu->mem, addr));
            if (page_cross) cycles++;
            break;

        /* SBC */
        case 0xE9: case 0xE5: case 0xF5: case 0xED: case 0xFD: case 0xF9: case 0xE1: case 0xF1:
        case 0xEB: /* illegal SBC */
            addr = get_addr(cpu, info->mode, &page_cross);
            do_sbc(cpu, mem_read(cpu->mem, addr));
            if (page_cross) cycles++;
            break;

        /* CMP */
        case 0xC9: case 0xC5: case 0xD5: case 0xCD: case 0xDD: case 0xD9: case 0xC1: case 0xD1:
            addr = get_addr(cpu, info->mode, &page_cross);
            do_cmp(cpu, cpu->a, mem_read(cpu->mem, addr));
            if (page_cross) cycles++;
            break;

        /* CPX */
        case 0xE0: case 0xE4: case 0xEC:
            addr = get_addr(cpu, info->mode, &page_cross);
            do_cmp(cpu, cpu->x, mem_read(cpu->mem, addr));
            break;

        /* CPY */
        case 0xC0: case 0xC4: case 0xCC:
            addr = get_addr(cpu, info->mode, &page_cross);
            do_cmp(cpu, cpu->y, mem_read(cpu->mem, addr));
            break;

        /* INC */
        case 0xE6: case 0xF6: case 0xEE: case 0xFE:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr) + 1;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* DEC */
        case 0xC6: case 0xD6: case 0xCE: case 0xDE:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr) - 1;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* INX, INY, DEX, DEY */
        case 0xE8: cpu->x++; set_nz(cpu, cpu->x); break;
        case 0xC8: cpu->y++; set_nz(cpu, cpu->y); break;
        case 0xCA: cpu->x--; set_nz(cpu, cpu->x); break;
        case 0x88: cpu->y--; set_nz(cpu, cpu->y); break;

        /* ASL accumulator */
        case 0x0A:
            cpu_set_flag(cpu, FLAG_C, cpu->a & 0x80);
            cpu->a <<= 1;
            set_nz(cpu, cpu->a);
            break;

        /* ASL memory */
        case 0x06: case 0x16: case 0x0E: case 0x1E:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            cpu_set_flag(cpu, FLAG_C, val & 0x80);
            val <<= 1;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* LSR accumulator */
        case 0x4A:
            cpu_set_flag(cpu, FLAG_C, cpu->a & 0x01);
            cpu->a >>= 1;
            set_nz(cpu, cpu->a);
            break;

        /* LSR memory */
        case 0x46: case 0x56: case 0x4E: case 0x5E:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            cpu_set_flag(cpu, FLAG_C, val & 0x01);
            val >>= 1;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* ROL accumulator */
        case 0x2A:
            tmp = cpu_flag(cpu, FLAG_C) ? 1 : 0;
            cpu_set_flag(cpu, FLAG_C, cpu->a & 0x80);
            cpu->a = (cpu->a << 1) | tmp;
            set_nz(cpu, cpu->a);
            break;

        /* ROL memory */
        case 0x26: case 0x36: case 0x2E: case 0x3E:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            tmp = cpu_flag(cpu, FLAG_C) ? 1 : 0;
            cpu_set_flag(cpu, FLAG_C, val & 0x80);
            val = (val << 1) | tmp;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* ROR accumulator */
        case 0x6A:
            tmp = cpu_flag(cpu, FLAG_C) ? 0x80 : 0;
            cpu_set_flag(cpu, FLAG_C, cpu->a & 0x01);
            cpu->a = (cpu->a >> 1) | tmp;
            set_nz(cpu, cpu->a);
            break;

        /* ROR memory */
        case 0x66: case 0x76: case 0x6E: case 0x7E:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            tmp = cpu_flag(cpu, FLAG_C) ? 0x80 : 0;
            cpu_set_flag(cpu, FLAG_C, val & 0x01);
            val = (val >> 1) | tmp;
            mem_write(cpu->mem, addr, val);
            set_nz(cpu, val);
            break;

        /* JMP */
        case 0x4C:
            cpu->pc = mem_read16(cpu->mem, cpu->pc);
            break;
        case 0x6C:
            addr = get_addr(cpu, IND, &page_cross);
            cpu->pc = addr;
            break;

        /* JSR */
        case 0x20:
            push16(cpu, cpu->pc + 1);
            cpu->pc = mem_read16(cpu->mem, cpu->pc);
            cpu->jsr_depth++;
            break;

        /* RTS */
        case 0x60:
            cpu->pc = pull16(cpu) + 1;
            cpu->jsr_depth--;
            if (cpu->finishing && cpu->jsr_depth <= cpu->finish_depth) {
                cpu->stop_reason = STOP_FINISH;
                cpu->running = false;
            }
            break;

        /* RTI */
        case 0x40:
            cpu->p = (pull8(cpu) & ~FLAG_B) | FLAG_U;
            cpu->pc = pull16(cpu);
            break;

        /* Branches */
        case 0x10: cycles += do_branch(cpu, !cpu_flag(cpu, FLAG_N)); break; /* BPL */
        case 0x30: cycles += do_branch(cpu, cpu_flag(cpu, FLAG_N)); break;  /* BMI */
        case 0x50: cycles += do_branch(cpu, !cpu_flag(cpu, FLAG_V)); break; /* BVC */
        case 0x70: cycles += do_branch(cpu, cpu_flag(cpu, FLAG_V)); break;  /* BVS */
        case 0x90: cycles += do_branch(cpu, !cpu_flag(cpu, FLAG_C)); break; /* BCC */
        case 0xB0: cycles += do_branch(cpu, cpu_flag(cpu, FLAG_C)); break;  /* BCS */
        case 0xD0: cycles += do_branch(cpu, !cpu_flag(cpu, FLAG_Z)); break; /* BNE */
        case 0xF0: cycles += do_branch(cpu, cpu_flag(cpu, FLAG_Z)); break;  /* BEQ */

        /* Flag instructions */
        case 0x18: cpu_set_flag(cpu, FLAG_C, false); break; /* CLC */
        case 0x38: cpu_set_flag(cpu, FLAG_C, true); break;  /* SEC */
        case 0x58: cpu_set_flag(cpu, FLAG_I, false); break; /* CLI */
        case 0x78: cpu_set_flag(cpu, FLAG_I, true); break;  /* SEI */
        case 0xB8: cpu_set_flag(cpu, FLAG_V, false); break; /* CLV */
        case 0xD8: cpu_set_flag(cpu, FLAG_D, false); break; /* CLD */
        case 0xF8: cpu_set_flag(cpu, FLAG_D, true); break;  /* SED */

        /* BRK */
        case 0x00:
            cpu->pc++;
            push16(cpu, cpu->pc);
            push8(cpu, cpu->p | FLAG_B | FLAG_U);
            cpu_set_flag(cpu, FLAG_I, true);
            cpu->pc = mem_read16(cpu->mem, VEC_IRQ);
            cpu->stop_reason = STOP_BRK;
            cpu->running = false;
            break;

        /* NOP */
        case 0xEA:
            break;

        /* Illegal NOPs with various addressing modes */
        case 0x04: case 0x44: case 0x64: /* ZP NOP */
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: /* ZPX NOP */
        case 0x0C: /* ABS NOP */
        case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: /* ABX NOP */
        case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: /* IMM NOP */
        case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA: /* IMP NOP */
            (void)get_addr(cpu, info->mode, &page_cross);
            break;

        /* LAX - Load A and X */
        case 0xA7: case 0xB7: case 0xAF: case 0xBF: case 0xA3: case 0xB3:
            addr = get_addr(cpu, info->mode, &page_cross);
            cpu->a = cpu->x = mem_read(cpu->mem, addr);
            set_nz(cpu, cpu->a);
            if (page_cross) cycles++;
            break;

        /* SAX - Store A AND X */
        case 0x87: case 0x97: case 0x8F: case 0x83:
            addr = get_addr(cpu, info->mode, &page_cross);
            mem_write(cpu->mem, addr, cpu->a & cpu->x);
            break;

        /* DCP - DEC + CMP */
        case 0xC7: case 0xD7: case 0xCF: case 0xDF: case 0xDB: case 0xC3: case 0xD3:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr) - 1;
            mem_write(cpu->mem, addr, val);
            do_cmp(cpu, cpu->a, val);
            break;

        /* ISC (ISB) - INC + SBC */
        case 0xE7: case 0xF7: case 0xEF: case 0xFF: case 0xFB: case 0xE3: case 0xF3:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr) + 1;
            mem_write(cpu->mem, addr, val);
            do_sbc(cpu, val);
            break;

        /* SLO - ASL + ORA */
        case 0x07: case 0x17: case 0x0F: case 0x1F: case 0x1B: case 0x03: case 0x13:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            cpu_set_flag(cpu, FLAG_C, val & 0x80);
            val <<= 1;
            mem_write(cpu->mem, addr, val);
            cpu->a |= val;
            set_nz(cpu, cpu->a);
            break;

        /* RLA - ROL + AND */
        case 0x27: case 0x37: case 0x2F: case 0x3F: case 0x3B: case 0x23: case 0x33:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            tmp = cpu_flag(cpu, FLAG_C) ? 1 : 0;
            cpu_set_flag(cpu, FLAG_C, val & 0x80);
            val = (val << 1) | tmp;
            mem_write(cpu->mem, addr, val);
            cpu->a &= val;
            set_nz(cpu, cpu->a);
            break;

        /* SRE - LSR + EOR */
        case 0x47: case 0x57: case 0x4F: case 0x5F: case 0x5B: case 0x43: case 0x53:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            cpu_set_flag(cpu, FLAG_C, val & 0x01);
            val >>= 1;
            mem_write(cpu->mem, addr, val);
            cpu->a ^= val;
            set_nz(cpu, cpu->a);
            break;

        /* RRA - ROR + ADC */
        case 0x67: case 0x77: case 0x6F: case 0x7F: case 0x7B: case 0x63: case 0x73:
            addr = get_addr(cpu, info->mode, &page_cross);
            val = mem_read(cpu->mem, addr);
            tmp = cpu_flag(cpu, FLAG_C) ? 0x80 : 0;
            cpu_set_flag(cpu, FLAG_C, val & 0x01);
            val = (val >> 1) | tmp;
            mem_write(cpu->mem, addr, val);
            do_adc(cpu, val);
            break;

        /* Invalid/unimplemented opcodes */
        default:
            cpu->stop_reason = STOP_INVALID_OPCODE;
            cpu->running = false;
            break;
    }

    cpu->cycles += cycles;
    return cycles;
}

void cpu_run(CPU *cpu) {
    cpu->running = true;
    cpu->stop_reason = STOP_NONE;
    while (cpu->running) {
        cpu_step(cpu);
    }
}

const char *cpu_opcode_name(uint8_t opcode) {
    return opcodes[opcode].name;
}

int cpu_disasm(Memory *mem, uint16_t addr, char *buf, size_t bufsize) {
    uint8_t opcode = mem_read(mem, addr);
    const OpcodeInfo *info = &opcodes[opcode];
    int len = 1;
    char operand[32] = "";

    switch (info->mode) {
        case IMP:
        case ACC:
            break;
        case IMM:
            snprintf(operand, sizeof(operand), " #$%02X", mem_read(mem, addr + 1));
            len = 2;
            break;
        case ZP:
            snprintf(operand, sizeof(operand), " $%02X", mem_read(mem, addr + 1));
            len = 2;
            break;
        case ZPX:
            snprintf(operand, sizeof(operand), " $%02X,X", mem_read(mem, addr + 1));
            len = 2;
            break;
        case ZPY:
            snprintf(operand, sizeof(operand), " $%02X,Y", mem_read(mem, addr + 1));
            len = 2;
            break;
        case ABS:
            snprintf(operand, sizeof(operand), " $%04X", mem_read16(mem, addr + 1));
            len = 3;
            break;
        case ABX:
            snprintf(operand, sizeof(operand), " $%04X,X", mem_read16(mem, addr + 1));
            len = 3;
            break;
        case ABY:
            snprintf(operand, sizeof(operand), " $%04X,Y", mem_read16(mem, addr + 1));
            len = 3;
            break;
        case IND:
            snprintf(operand, sizeof(operand), " ($%04X)", mem_read16(mem, addr + 1));
            len = 3;
            break;
        case IZX:
            snprintf(operand, sizeof(operand), " ($%02X,X)", mem_read(mem, addr + 1));
            len = 2;
            break;
        case IZY:
            snprintf(operand, sizeof(operand), " ($%02X),Y", mem_read(mem, addr + 1));
            len = 2;
            break;
        case REL: {
            int8_t offset = (int8_t)mem_read(mem, addr + 1);
            snprintf(operand, sizeof(operand), " $%04X", (addr + 2 + offset) & 0xFFFF);
            len = 2;
            break;
        }
    }

    snprintf(buf, bufsize, "%s%s", info->name, operand);
    return len;
}
