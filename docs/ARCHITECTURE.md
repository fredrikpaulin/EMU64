# EMU64 Architecture

This document describes the internal architecture of EMU64 for developers who want to understand, modify, or extend the emulator.

## Overview

EMU64 is structured as a collection of loosely-coupled modules:

```
┌─────────────────────────────────────────────────────────────┐
│                         CLI (cli.c)                         │
│              REPL, command parsing, scripting               │
├─────────────────────────────────────────────────────────────┤
│                     Debugger (debugger.c)                   │
│           Breakpoints, watchpoints, stepping                │
├───────────────┬─────────────────────────┬───────────────────┤
│   Symbols     │         CPU             │     KERNAL        │
│  (symbols.c)  │       (cpu.c)           │   (kernal.c)      │
│               │   6502 emulation        │   Stubs, I/O      │
├───────────────┴──────────┬──────────────┴───────────────────┤
│                       Memory (memory.c)                     │
│                 64KB RAM, ROMs, I/O routing                 │
├──────────────────────────┼──────────────────────────────────┤
│        VIC-II            │           CIA x2                 │
│       (vic.c)            │         (cia.c)                  │
│    Raster counter        │    Timers, interrupts            │
└──────────────────────────┴──────────────────────────────────┘
```

## Module Descriptions

### CPU (`cpu.c`, `cpu.h`)

The heart of the emulator - a cycle-accurate 6502 CPU implementation.

**Key structures:**
```c
typedef struct CPU {
    uint8_t a, x, y;      // Registers
    uint8_t sp;           // Stack pointer
    uint8_t p;            // Status flags
    uint16_t pc;          // Program counter
    Memory *mem;          // Memory reference
    uint64_t cycles;      // Total cycles executed
    bool running;         // Execution state
    StopReason stop_reason;
    KernalTrapFn kernal_trap;  // KERNAL trap callback
    bool irq_pending;     // IRQ line state
    bool nmi_pending;     // NMI line state
} CPU;
```

**Opcode table:**
All 256 opcodes are defined in a table with handler functions. This includes:
- All official 6502 instructions
- Stable illegal opcodes: LAX, SAX, DCP, ISC, SLO, RLA, SRE, RRA

**Addressing modes:**
- IMP (Implied), ACC (Accumulator), IMM (Immediate)
- ZP, ZPX, ZPY (Zero page variants)
- ABS, ABX, ABY (Absolute variants)
- IND, IZX, IZY (Indirect variants)
- REL (Relative for branches)

**Execution loop:**
```
1. Check KERNAL trap (PC >= $FF00)
2. Fetch opcode
3. Decode via opcode table
4. Execute instruction
5. Update cycle count
6. Check interrupts (IRQ/NMI)
```

### Memory (`memory.c`, `memory.h`)

Manages the 64KB address space with I/O chip routing and optional ROM banking.

**Memory map:**
```
$0000-$00FF   Zero Page
$0100-$01FF   Stack
$0200-$03FF   BASIC input buffer, system variables
$0400-$07FF   Screen RAM (1000 bytes)
$0800-$9FFF   BASIC program area / free RAM
$A000-$BFFF   BASIC ROM (when loaded) or RAM
$C000-$CFFF   Free RAM
$D000-$D3FF   VIC-II registers
$D400-$D7FF   SID registers (not implemented)
$D800-$DBFF   Color RAM
$DC00-$DCFF   CIA1 registers
$DD00-$DDFF   CIA2 registers
$DE00-$DFFF   I/O expansion (unmapped)
$E000-$FFFF   KERNAL ROM (when loaded) or RAM
```

**I/O routing in `mem_read()`:**
```c
if (addr >= 0xD000 && addr < 0xD400)
    return vic_read(&mem->vic, addr & 0x3F);
if (addr >= 0xDC00 && addr < 0xDD00)
    return cia_read(&mem->cia1, addr & 0x0F);
// ... etc
```

**ROM banking:**
When ROMs are loaded, reads check the $01 processor port:
- Bit 0+1 set: BASIC ROM visible at $A000-$BFFF
- Bit 1 set: KERNAL ROM visible at $E000-$FFFF
- Bit 2 clear: Character ROM visible at $D000-$DFFF

### VIC-II (`vic.c`, `vic.h`)

Minimal VIC-II implementation for raster timing.

**Key registers:**
| Address | Register | Description |
|---------|----------|-------------|
| $D011 | Control 1 | Bit 7 = raster counter bit 8 |
| $D012 | Raster | Current raster line (bits 0-7) |
| $D019 | IRQ flags | Raster IRQ flag |
| $D01A | IRQ mask | Raster IRQ enable |

**Raster calculation:**
```c
// PAL timing: 63 cycles per line, 312 lines per frame
line = (vic->total_cycles / 63) % 312;
```

The raster counter is calculated from total CPU cycles, not maintained as state. This simplifies the implementation while providing accurate timing for programs that poll the raster register.

### CIA (`cia.c`, `cia.h`)

Two CIA 6526 chips provide timers and interrupts.

**Timer operation:**
1. Latch value written to Timer Lo/Hi registers
2. Timer started via Control Register
3. Timer counts down each cycle
4. On underflow: sets ICR flag, optionally generates interrupt
5. One-shot mode: stops; Continuous mode: reloads from latch

**Registers per CIA:**
| Offset | Register | Description |
|--------|----------|-------------|
| $04-05 | Timer A | Current value (lo/hi) |
| $06-07 | Timer B | Current value (lo/hi) |
| $0D | ICR | Interrupt Control (read: flags, write: mask) |
| $0E | CRA | Control Register A |
| $0F | CRB | Control Register B |

**Interrupt generation:**
- CIA1 generates IRQ (directly to CPU)
- CIA2 generates NMI (directly to CPU)

### KERNAL (`kernal.c`, `kernal.h`)

Provides stub implementations for C64 KERNAL routines.

**Trap mechanism:**
Before each instruction fetch, if PC >= $FF00, the KERNAL trap is checked:
```c
bool kernal_trap(CPU *cpu, uint16_t addr) {
    switch (addr) {
        case KERNAL_CHROUT:  // $FFD2
            // Capture character to buffer
            // Simulate RTS
            return true;
        // ...
    }
    return false;  // Not a known trap
}
```

**RTS simulation:**
Traps must simulate the RTS that would end the real KERNAL routine:
```c
cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
cpu->sp += 2;
```

**File I/O:**
LOAD and SAVE use the host filesystem directly:
- Filenames converted from PETSCII to ASCII
- PRG format: 2-byte load address header + data
- Files opened relative to current working directory

### Debugger (`debugger.c`, `debugger.h`)

Execution control and state inspection.

**Breakpoints:**
```c
typedef struct {
    uint16_t addr;
    bool enabled;
    int hit_count;
} Breakpoint;
```

Breakpoints are checked after each instruction before the next fetch.

**Watchpoints:**
```c
typedef struct {
    uint16_t addr;
    bool on_read;
    bool on_write;
    bool enabled;
} Watchpoint;
```

Watchpoints are checked by the debugger's memory access wrappers.

**Step modes:**
- `step`: Execute one instruction
- `next`: Execute one instruction, but if it's JSR, run until RTS
- `finish`: Track JSR/RTS depth, run until depth returns to 0

### Symbols (`symbols.c`, `symbols.h`)

VICE-compatible symbol file support.

**File format:**
```
al C:1000 .start
al C:102D .result
```

**Lookups:**
- `sym_by_addr()`: Get label for address
- `sym_by_name()`: Get address for label
- `sym_parse_addr()`: Parse address or symbol name

### CLI (`cli.c`, `cli.h`)

Command-line interface and scripting.

**Command parsing:**
Simple token-based parsing with space delimiters. Commands are dispatched via a series of `strcmp()` checks.

**JSON mode:**
When enabled, all output is formatted as JSON objects for machine parsing.

**Variables:**
Script variables can be set and retrieved:
```c
set myvar 42
assert reg a == $myvar  // (if implemented)
```

## Data Flow

### Program Execution

```
1. main.c: Parse arguments, load PRG
2. cli.c: Enter REPL or batch mode
3. debugger.c: Handle 'run' command
4. cpu.c: Execute instructions in loop
   - Check kernal_trap before each instruction
   - Fetch, decode, execute
   - Update chips (VIC, CIA) periodically
5. debugger.c: Check breakpoints/watchpoints
6. cli.c: Display results, wait for command
```

### KERNAL I/O

```
1. 6502 program: JSR $FFD2 (CHROUT)
2. cpu.c: Detects PC in KERNAL area, calls trap
3. kernal.c: Handles $FFD2
   - Read character from A register
   - Convert PETSCII to ASCII
   - Append to output buffer
   - Simulate RTS
4. cpu.c: Continue execution
```

## Extending EMU64

### Adding a New KERNAL Routine

1. Add constant to `kernal.h`:
   ```c
   #define KERNAL_NEWROUTINE 0xFFxx
   ```

2. Add case to `kernal_trap()` in `kernal.c`:
   ```c
   case KERNAL_NEWROUTINE: {
       // Implementation
       // Remember to simulate RTS!
       cpu->pc = (mem_read(...) | ...) + 1;
       cpu->sp += 2;
       return true;
   }
   ```

### Adding a New Debugger Command

1. Add handler function in `cli.c`:
   ```c
   static void cmd_newcmd(CLI *cli, const char *args) {
       // Implementation
   }
   ```

2. Add to command dispatch in `cli_exec()`:
   ```c
   else if (strcasecmp(cmd, "newcmd") == 0) {
       cmd_newcmd(cli, args);
   }
   ```

3. Update `cmd_help()` to document the command.

### Adding a New I/O Chip

1. Create `chip.h` with structure and function declarations
2. Create `chip.c` with implementation
3. Add chip instance to Memory struct in `memory.h`
4. Initialize in `mem_init()`
5. Route I/O in `mem_read()` and `mem_write()`
6. Update chip state in `update_chip_state()` (debugger.c)

## Build System

Simple Makefile with minimal dependencies:

```makefile
CC = cc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2
```

**Targets:**
- `make`: Release build
- `make debug`: Debug build with `-g`
- `make test`: Run test suite
- `make clean`: Remove build artifacts

## Code Conventions

- Pure C99, no external dependencies
- Function prefixes: `cpu_`, `mem_`, `dbg_`, `sym_`, `kernal_`, `cli_`, `vic_`, `cia_`
- Use `uint8_t`, `uint16_t` from `<stdint.h>`
- Error handling: return false/0/NULL on failure
- Memory: caller allocates, callee initializes
