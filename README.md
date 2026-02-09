# EMU64

A headless Commodore 64 emulator for automated testing and debugging of 6502 assembly programs.

## Features

- **Full 6502 CPU emulation** - All official opcodes plus stable illegals (LAX, SAX, DCP, ISC, SLO, RLA, SRE, RRA)
- **Interactive debugger** - Breakpoints, watchpoints, single-stepping, step-over, finish
- **KERNAL stubs** - CHROUT, GETIN, LOAD, SAVE, and more
- **CIA timers** - Timer A/B with interrupt generation
- **VIC-II raster** - Raster counter for timing loops
- **Symbol support** - VICE-compatible `.sym` files, auto-loaded
- **Batch scripting** - Automated test execution with assertions
- **JSON output** - Machine-readable output for tooling integration
- **Optional ROM loading** - Load real C64 BASIC/KERNAL/Character ROMs
- **Pure C99** - No external dependencies

## Quick Start

```bash
# Build
make

# Run a program
./build/emu64 program.prg -e "run"

# Interactive debugging
./build/emu64 program.prg
> break $1000
> run
> regs
> mem $0400 64
```

## Installation

### Building from Source

```bash
git clone https://github.com/fredrikpaulin/EMU64.git
cd EMU64
make
```

Requires a C99-compatible compiler (gcc, clang).

### Build Targets

```bash
make          # Release build -> build/emu64
make debug    # Debug build with symbols
make test     # Run test suite
make clean    # Remove build artifacts
```

## Usage

### Command Line

```bash
emu64 [options] [file.prg]
```

| Option             | Description              |
| ------------------ | ------------------------ |
| `-e <cmd>`         | Execute command and exit |
| `-b <file>`        | Execute batch file       |
| `-s <file>`        | Load symbol file         |
| `-j, --json`       | JSON output mode         |
| `--basic <file>`   | Load BASIC ROM (8KB)     |
| `--kernal <file>`  | Load KERNAL ROM (8KB)    |
| `--chargen <file>` | Load Character ROM (4KB) |
| `-h, --help`       | Show help                |
| `-v, --version`    | Show version             |

### Examples

```bash
# Run until BRK instruction
emu64 program.prg -e "run"

# Run with JSON output for CI/CD
emu64 program.prg --json -e "run"

# Execute a test script
emu64 program.prg -b test_script.txt

# Load with actual C64 ROMs
emu64 program.prg --kernal kernal.rom --basic basic.rom
```

## Debugger Commands

| Command               | Description                            |
| --------------------- | -------------------------------------- |
| `run [addr]`          | Run from address (default: current PC) |
| `step [n]`            | Single step n instructions             |
| `next`                | Step over JSR                          |
| `finish`              | Run until RTS                          |
| `regs`                | Show CPU registers                     |
| `disasm [addr] [n]`   | Disassemble n instructions             |
| `mem <addr> [n]`      | Memory dump                            |
| `break <addr>`        | Set breakpoint                         |
| `break clear`         | Clear all breakpoints                  |
| `watch <addr> [r\|w]` | Set watchpoint                         |
| `sym [file]`          | Load/show symbols                      |
| `set <var> <val>`     | Set script variable                    |
| `assert <expr>`       | Assert condition                       |
| `output`              | Show KERNAL output                     |
| `input <text>`        | Inject keyboard input                  |
| `reset`               | Reset CPU                              |
| `quit`                | Exit                                   |

## Assertions

For automated testing, assertions verify CPU and memory state:

```
assert reg a == $42      # Check accumulator
assert reg x != 0        # Check X register
assert mem $0400 == $20  # Check memory location
```

## Symbol Files

EMU64 uses VICE-compatible symbol format. When loading `program.prg`, it automatically looks for `program.sym`:

```
al C:1000 .start
al C:102D .result
al C:1050 .buffer
```

Symbols can be used in place of addresses in debugger commands.

## KERNAL Routines

EMU64 provides stub implementations for common KERNAL calls:

| Address | Name   | Description                           |
| ------- | ------ | ------------------------------------- |
| `$FFD2` | CHROUT | Output character (captured to buffer) |
| `$FFE4` | GETIN  | Get character from keyboard buffer    |
| `$FFBD` | SETNAM | Set filename for I/O                  |
| `$FFBA` | SETLFS | Set file parameters                   |
| `$FFD5` | LOAD   | Load file from host filesystem        |
| `$FFD8` | SAVE   | Save memory to host filesystem        |

## Project Structure

```
EMU64/
├── src/           # Source files
│   ├── cpu.c      # 6502 CPU emulation
│   ├── memory.c   # Memory management
│   ├── debugger.c # Breakpoints, stepping
│   ├── kernal.c   # KERNAL stubs
│   ├── vic.c      # VIC-II emulation
│   ├── cia.c      # CIA timer emulation
│   └── cli.c      # Command interface
├── include/       # Header files
├── test/          # Test programs
├── docs/          # Documentation
├── references/    # PDF references
└── Makefile
```

## Documentation

Detailed documentation is available in the [`docs/`](docs/) directory:

- [User Guide](docs/USER_GUIDE.md) - Complete command reference and examples
- [Architecture](docs/ARCHITECTURE.md) - Technical overview of internals
- [C API Reference](docs/API.md) - Embedding EMU64 in your applications
- [Testing Guide](docs/TESTING.md) - Running and writing tests

## Test Suite

Run the test suite to verify everything works:

```bash
make test
```

The test suite validates CPU emulation, debugger commands, CIA timers, VIC raster, and KERNAL file I/O.

## License

MIT License - see [LICENSE](LICENSE) for details.

## Contributing

Contributions are welcome! Please read the [Architecture](docs/ARCHITECTURE.md) document to understand the codebase structure.

## Acknowledgments

- 6502 opcode reference from various online sources
- VICE emulator for symbol file format compatibility
- C64 community for documentation and testing resources
