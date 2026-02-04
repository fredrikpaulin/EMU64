# EMU64 C API Reference

This document describes how to embed EMU64 in your own C applications.

## Overview

EMU64 can be used as a library by including the header files and linking against the object files. The main components are:

- **Memory** - 64KB address space with I/O routing
- **CPU** - 6502 processor emulation
- **KERNAL** - C64 KERNAL routine stubs
- **Debugger** - Breakpoints and execution control
- **Symbols** - Symbol table management

## Quick Start

```c
#include "emu64.h"

int main(void) {
    Memory mem;
    CPU cpu;
    Kernal kernal;

    // Initialize
    mem_init(&mem);
    cpu_init(&cpu, &mem);
    kernal_init(&kernal, &mem);
    kernal_set_global(&kernal);
    cpu_set_kernal_trap(&cpu, kernal_trap);

    // Load program
    uint16_t addr = mem_load_prg(&mem, "program.prg");
    cpu.pc = addr;

    // Run until BRK
    cpu_run(&cpu);

    // Check results
    printf("A=%02X X=%02X Y=%02X\n", cpu.a, cpu.x, cpu.y);
    printf("Output: %s\n", kernal_get_output(&kernal));

    return 0;
}
```

## Memory API

### Types

```c
typedef struct {
    uint8_t ram[65536];
    uint8_t color_ram[1024];
    VIC vic;
    CIA cia1, cia2;
    uint8_t basic_rom[8192];
    uint8_t kernal_rom[8192];
    uint8_t char_rom[4096];
    bool basic_loaded, kernal_loaded, char_loaded;
} Memory;
```

### Functions

#### `void mem_init(Memory *mem)`
Initialize memory to power-on state. Sets default values for the 6510 I/O port and initializes all chips.

#### `uint8_t mem_read(Memory *mem, uint16_t addr)`
Read a byte from the address space. Handles I/O chip routing and ROM banking.

#### `void mem_write(Memory *mem, uint16_t addr, uint8_t val)`
Write a byte to the address space. Handles I/O chip routing. ROM areas are always written to underlying RAM.

#### `uint16_t mem_read16(Memory *mem, uint16_t addr)`
Read a 16-bit little-endian word.

#### `void mem_write16(Memory *mem, uint16_t addr, uint16_t val)`
Write a 16-bit little-endian word.

#### `uint16_t mem_load_prg(Memory *mem, const char *filename)`
Load a PRG file into memory. Returns load address on success, 0 on failure.

#### `uint16_t mem_load_prg_buf(Memory *mem, const uint8_t *buf, size_t len)`
Load a PRG from a memory buffer. Returns load address on success, 0 on failure.

#### `bool mem_load_basic_rom(Memory *mem, const char *filename)`
Load an 8KB BASIC ROM file. Returns true on success.

#### `bool mem_load_kernal_rom(Memory *mem, const char *filename)`
Load an 8KB KERNAL ROM file. Returns true on success.

#### `bool mem_load_char_rom(Memory *mem, const char *filename)`
Load a 4KB Character ROM file. Returns true on success.

## CPU API

### Types

```c
typedef enum {
    STOP_NONE,
    STOP_BRK,
    STOP_BREAKPOINT,
    STOP_WATCHPOINT,
    STOP_STEP,
    STOP_FINISH
} StopReason;

typedef bool (*KernalTrapFn)(CPU *cpu, uint16_t addr);

typedef struct {
    uint8_t a, x, y, sp, p;
    uint16_t pc;
    Memory *mem;
    uint64_t cycles;
    bool running;
    StopReason stop_reason;
    KernalTrapFn kernal_trap;
    bool irq_pending;
    bool nmi_pending;
} CPU;
```

### Status Flags

```c
#define FLAG_C  0x01  // Carry
#define FLAG_Z  0x02  // Zero
#define FLAG_I  0x04  // Interrupt disable
#define FLAG_D  0x08  // Decimal mode
#define FLAG_B  0x10  // Break (only on stack)
#define FLAG_U  0x20  // Unused (always 1)
#define FLAG_V  0x40  // Overflow
#define FLAG_N  0x80  // Negative
```

### Functions

#### `void cpu_init(CPU *cpu, Memory *mem)`
Initialize CPU to power-on state.

#### `void cpu_reset(CPU *cpu)`
Reset CPU (reads reset vector from $FFFC/$FFFD).

#### `int cpu_step(CPU *cpu)`
Execute one instruction. Returns number of cycles consumed.

#### `void cpu_run(CPU *cpu)`
Run until a stop condition (BRK, breakpoint, etc). Sets `cpu->stop_reason`.

#### `void cpu_set_kernal_trap(CPU *cpu, KernalTrapFn fn)`
Set the KERNAL trap callback function.

#### `bool cpu_flag(CPU *cpu, uint8_t flag)`
Check if a status flag is set.

#### `void cpu_set_flag(CPU *cpu, uint8_t flag, bool value)`
Set or clear a status flag.

#### `void cpu_trigger_irq(CPU *cpu)`
Signal an IRQ (maskable interrupt).

#### `void cpu_trigger_nmi(CPU *cpu)`
Signal an NMI (non-maskable interrupt).

### Disassembly

#### `int cpu_disasm(CPU *cpu, uint16_t addr, char *buf, size_t size)`
Disassemble one instruction at addr. Returns instruction length in bytes.

## KERNAL API

### Types

```c
typedef struct {
    Memory *mem;
    char output[4096];
    size_t output_len;
    char input[256];
    size_t input_pos, input_len;
    bool echo_output;
    char filename[256];
    uint8_t filename_len;
    uint8_t current_device;
    uint8_t secondary_addr;
    uint8_t status;
} Kernal;
```

### Functions

#### `void kernal_init(Kernal *k, Memory *mem)`
Initialize KERNAL state.

#### `void kernal_reset(Kernal *k)`
Reset KERNAL to initial state.

#### `void kernal_set_global(Kernal *k)`
Set as the global KERNAL instance (required for trap handler).

#### `Kernal *kernal_get_global(void)`
Get the global KERNAL instance.

#### `bool kernal_trap(CPU *cpu, uint16_t addr)`
KERNAL trap handler. Pass to `cpu_set_kernal_trap()`.

#### `void kernal_inject_input(Kernal *k, const char *str)`
Inject text into the keyboard buffer for GETIN/CHRIN.

#### `const char *kernal_get_output(Kernal *k)`
Get the captured CHROUT output as a null-terminated string.

#### `void kernal_clear_output(Kernal *k)`
Clear the output buffer.

### Conversion Functions

#### `char petscii_to_ascii(uint8_t c)`
Convert PETSCII character to ASCII.

#### `char screen_to_ascii(uint8_t c)`
Convert C64 screen code to ASCII.

## Debugger API

### Types

```c
typedef struct {
    uint16_t addr;
    bool enabled;
    int hit_count;
} Breakpoint;

typedef struct {
    uint16_t addr;
    bool on_read;
    bool on_write;
    bool enabled;
} Watchpoint;

typedef struct {
    CPU *cpu;
    Symbols *symbols;
    Breakpoint breakpoints[MAX_BREAKPOINTS];
    int num_breakpoints;
    Watchpoint watchpoints[MAX_WATCHPOINTS];
    int num_watchpoints;
    // ... internal state
} Debugger;
```

### Functions

#### `void dbg_init(Debugger *dbg, CPU *cpu, Symbols *symbols)`
Initialize debugger.

#### `int dbg_add_breakpoint(Debugger *dbg, uint16_t addr)`
Add a breakpoint. Returns index or -1 on failure.

#### `bool dbg_remove_breakpoint(Debugger *dbg, uint16_t addr)`
Remove a breakpoint. Returns true if found.

#### `void dbg_clear_breakpoints(Debugger *dbg)`
Remove all breakpoints.

#### `int dbg_add_watchpoint(Debugger *dbg, uint16_t addr, bool on_read, bool on_write)`
Add a watchpoint. Returns index or -1 on failure.

#### `void dbg_step(Debugger *dbg)`
Execute one instruction.

#### `void dbg_step_over(Debugger *dbg)`
Step over JSR.

#### `void dbg_finish(Debugger *dbg)`
Run until RTS.

#### `void dbg_run(Debugger *dbg)`
Run until stop condition.

## Symbols API

### Types

```c
typedef struct {
    char name[64];
    uint16_t addr;
} Symbol;

typedef struct {
    Symbol symbols[MAX_SYMBOLS];
    int num_symbols;
} Symbols;
```

### Functions

#### `void sym_init(Symbols *sym)`
Initialize symbol table.

#### `bool sym_load(Symbols *sym, const char *filename)`
Load VICE-format symbol file.

#### `const char *sym_by_addr(Symbols *sym, uint16_t addr)`
Look up symbol by address. Returns NULL if not found.

#### `bool sym_by_name(Symbols *sym, const char *name, uint16_t *addr)`
Look up address by symbol name. Returns true if found.

#### `bool sym_parse_addr(Symbols *sym, const char *str, uint16_t *addr)`
Parse address string (hex, decimal, or symbol name).

## VIC-II API

### Functions

#### `void vic_init(VIC *vic)`
Initialize VIC-II state.

#### `uint8_t vic_read(VIC *vic, uint8_t reg)`
Read VIC-II register (reg = 0-63).

#### `void vic_write(VIC *vic, uint8_t reg, uint8_t val)`
Write VIC-II register.

#### `void vic_update(VIC *vic, int cycles)`
Update VIC-II state (advance raster counter).

## CIA API

### Functions

#### `void cia_init(CIA *cia)`
Initialize CIA state.

#### `uint8_t cia_read(CIA *cia, uint8_t reg)`
Read CIA register (reg = 0-15).

#### `void cia_write(CIA *cia, uint8_t reg, uint8_t val)`
Write CIA register.

#### `void cia_update(CIA *cia, int cycles, bool *irq_out)`
Update CIA timers. Sets `*irq_out = true` if interrupt triggered.

## Example: Custom Test Harness

```c
#include "emu64.h"
#include <stdio.h>

bool run_test(const char *prg_file, uint8_t expected_a) {
    Memory mem;
    CPU cpu;
    Kernal kernal;

    mem_init(&mem);
    cpu_init(&cpu, &mem);
    kernal_init(&kernal, &mem);
    kernal_set_global(&kernal);
    cpu_set_kernal_trap(&cpu, kernal_trap);

    uint16_t addr = mem_load_prg(&mem, prg_file);
    if (addr == 0) {
        fprintf(stderr, "Failed to load %s\n", prg_file);
        return false;
    }

    cpu.pc = addr;
    cpu_run(&cpu);

    if (cpu.a != expected_a) {
        fprintf(stderr, "FAIL: A=%02X, expected %02X\n",
                cpu.a, expected_a);
        return false;
    }

    printf("PASS: %s\n", prg_file);
    return true;
}

int main(void) {
    int passed = 0, failed = 0;

    if (run_test("test1.prg", 0x42)) passed++; else failed++;
    if (run_test("test2.prg", 0xFF)) passed++; else failed++;

    printf("\nResults: %d passed, %d failed\n", passed, failed);
    return failed > 0 ? 1 : 0;
}
```

## Example: Memory Monitor

```c
#include "emu64.h"
#include <stdio.h>

// Custom memory write hook
void my_mem_write(Memory *mem, uint16_t addr, uint8_t val) {
    if (addr >= 0x0400 && addr < 0x07E8) {
        printf("Screen write: $%04X = $%02X ('%c')\n",
               addr, val, screen_to_ascii(val));
    }
    mem_write(mem, addr, val);
}

// Wrap CPU to use custom write
void monitored_step(CPU *cpu) {
    // ... intercept writes during step
    cpu_step(cpu);
}
```

## Linking

Compile with:
```bash
cc -std=c99 -Iinclude -c myprogram.c
cc -o myprogram myprogram.o \
    build/cpu.o build/memory.o build/kernal.o \
    build/debugger.o build/symbols.o \
    build/vic.o build/cia.o
```

Or create a static library:
```bash
ar rcs libemu64.a build/*.o
cc -o myprogram myprogram.o -L. -lemu64
```
