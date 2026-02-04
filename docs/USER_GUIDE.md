# EMU64 User Guide

This guide covers all command-line options, debugger commands, and usage patterns for EMU64.

## Command-Line Options

```
emu64 [options] [file.prg]
```

| Option | Description |
|--------|-------------|
| `-e <cmd>` | Execute a debugger command and exit |
| `-b <file>` | Execute commands from a batch file |
| `-s <file>` | Load a symbol file (VICE format) |
| `-j, --json` | Enable JSON output mode for tooling |
| `--basic <file>` | Load BASIC ROM (8KB) |
| `--kernal <file>` | Load KERNAL ROM (8KB) |
| `--chargen <file>` | Load Character ROM (4KB) |
| `-h, --help` | Show help message |
| `-v, --version` | Show version number |

### Examples

```bash
# Run a program until BRK
emu64 myprogram.prg -e "run"

# Run with JSON output
emu64 myprogram.prg --json -e "run"

# Execute a batch test script
emu64 myprogram.prg -b test_script.txt

# Load with specific symbol file
emu64 myprogram.prg -s mysymbols.sym

# Load with actual C64 ROMs
emu64 myprogram.prg --kernal kernal.rom --basic basic.rom
```

## Debugger Commands

### Execution Control

| Command | Description |
|---------|-------------|
| `run [addr]` | Run from address (default: current PC) |
| `step [n]` | Execute n instructions (default: 1) |
| `next` | Step over JSR (execute subroutine without stepping into it) |
| `finish` | Run until RTS (return from current subroutine) |
| `reset` | Reset the CPU to power-on state |

**Stop Conditions:**
- `BRK` instruction (treated as debugger breakpoint)
- Breakpoint hit
- Watchpoint triggered

### Inspection

| Command | Description |
|---------|-------------|
| `regs` | Display all CPU registers and flags |
| `disasm [addr] [n]` | Disassemble n instructions at address |
| `mem <addr> [n]` | Display n bytes of memory (default: 16) |
| `sym [file]` | Load symbol file or show loaded symbols |
| `output` | Show captured KERNAL CHROUT output |

**Register Display Format:**
```
PC=1000 A=42 X=0A Y=00 SP=FF P=31 [--U--I-C]
```

Flags: `N`=Negative, `V`=Overflow, `U`=Unused (always 1), `B`=Break, `D`=Decimal, `I`=Interrupt disable, `Z`=Zero, `C`=Carry

### Breakpoints and Watchpoints

| Command | Description |
|---------|-------------|
| `break <addr>` | Set breakpoint at address |
| `break clear` | Remove all breakpoints |
| `watch <addr> [r\|w]` | Set watchpoint (r=read, w=write, default=both) |

**Examples:**
```
break $1000          # Break when PC reaches $1000
break start          # Break at symbol 'start'
watch $0400 w        # Break on write to screen RAM
watch $D012 r        # Break on reading raster register
```

### Variables and Assertions

| Command | Description |
|---------|-------------|
| `set <name> <value>` | Set a script variable |
| `assert <expr>` | Assert a condition (fail-fast) |

**Assert Syntax:**
```
assert reg <r> <op> <value>    # Register assertion
assert mem <addr> <op> <value> # Memory assertion
```

Where `<op>` is: `==`, `!=`, `<`, `>`, `<=`, `>=`

**Examples:**
```
assert reg a == $42      # A register equals $42
assert reg x != 0        # X register is not zero
assert mem $0400 == $20  # Screen position 0 is space
```

### I/O Commands

| Command | Description |
|---------|-------------|
| `output` | Display KERNAL output buffer |
| `input <text>` | Inject text into keyboard buffer |
| `load <file>` | Load a PRG file |

### Other Commands

| Command | Description |
|---------|-------------|
| `help` | Show command summary |
| `quit` | Exit the emulator |

## Address Formats

Addresses can be specified in multiple formats:

| Format | Example | Description |
|--------|---------|-------------|
| Hex with `$` | `$1000` | Standard 6502 hex notation |
| Hex with `0x` | `0x1000` | C-style hex notation |
| Decimal | `4096` | Plain decimal number |
| Symbol | `start` | Symbol from loaded .sym file |

## Batch Scripting

Create a text file with one command per line:

```
# test_program.txt
break $1020
run
assert reg a == 255
mem $0400 40
quit
```

Run with:
```bash
emu64 program.prg -b test_program.txt
```

Comments start with `#` and blank lines are ignored.

## JSON Output Mode

Use `--json` or `-j` for machine-readable output:

```bash
emu64 program.prg --json -e "run"
```

Output:
```json
{"stopped": "BRK", "pc": "0000", "a": "FF", "x": "01", "y": "00", "sp": "FA", "p": "A5"}
```

Useful for:
- CI/CD pipeline integration
- IDE tooling
- Automated test frameworks

## Symbol Files

EMU64 uses VICE-compatible symbol files:

```
al C:1000 .start
al C:102D .result
al C:1050 .buffer
```

Format: `al C:<hex_addr> .<label_name>`

**Auto-loading:** When loading `program.prg`, EMU64 automatically looks for `program.sym`.

## KERNAL Routines

EMU64 provides stub implementations for common KERNAL routines:

| Address | Name | Description |
|---------|------|-------------|
| `$FFD2` | CHROUT | Output character (captured to buffer) |
| `$FFE4` | GETIN | Get character from keyboard buffer |
| `$FFCF` | CHRIN | Input character |
| `$FFBD` | SETNAM | Set filename for I/O |
| `$FFBA` | SETLFS | Set file parameters |
| `$FFD5` | LOAD | Load file from host filesystem |
| `$FFD8` | SAVE | Save memory to host filesystem |
| `$FFB7` | READST | Read I/O status |
| `$FFE1` | STOP | Check STOP key (always returns "not pressed") |

### File I/O Example

```asm
    ; Set filename
    lda #8              ; filename length
    ldx #<filename
    ldy #>filename
    jsr $FFBD           ; SETNAM

    ; Set device
    lda #0
    ldx #8              ; device 8
    ldy #0
    jsr $FFBA           ; SETLFS

    ; Load file
    lda #0              ; 0 = use file's load address
    jsr $FFD5           ; LOAD
    ; Returns: X/Y = end address, C = error flag

filename:
    .text "DATA.PRG"
```

## Memory Banking

When ROMs are loaded via `--kernal`, `--basic`, or `--chargen`, the emulator respects the 6510 processor port at $01:

| Bit | Name | Function |
|-----|------|----------|
| 0 | LORAM | BASIC ROM visible at $A000-$BFFF |
| 1 | HIRAM | KERNAL ROM visible at $E000-$FFFF |
| 2 | CHAREN | I/O vs Char ROM at $D000-$DFFF |

Default value: `$37` (all ROMs and I/O visible)

**Note:** When KERNAL ROM is loaded, BRK uses the actual ROM interrupt vectors instead of returning to the debugger.

## Tips and Tricks

### Quick Program Testing
```bash
# Run and check final register value
emu64 test.prg -e "run" -e "regs"
```

### Memory Inspection After Run
```bash
# Check screen memory after program runs
emu64 demo.prg -e "run" -e "mem \$0400 40"
```

### Automated Testing with Assertions
```bash
# Batch file: test.txt
run
assert reg a == $42
assert mem $1000 == $FF
quit
```
```bash
emu64 program.prg -b test.txt && echo "Tests passed!"
```

### Debugging Infinite Loops
```bash
# Set breakpoint, run, inspect
emu64 buggy.prg
> break $1050
> run
> regs
> disasm
```
