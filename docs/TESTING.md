# EMU64 Testing Guide

This document covers how to run the test suite, write new tests, and use EMU64 for automated testing of 6502 programs.

## Running the Test Suite

### Quick Start

```bash
# From EMU64 root directory
make test

# Or run directly
./test/run_tests.sh ./build/emu64
```

### Test Output

```
Testing help... PASS
Testing version... PASS
Testing load prg... PASS
Testing json output... PASS
Testing disasm with symbols... PASS
Testing symbol list... PASS
Testing mem dump... PASS
Testing assert after run... PASS
Testing breakpoint... PASS
Testing step... PASS
Testing CIA timer... PASS
Testing VIC raster... PASS
Testing KERNAL LOAD... PASS
Testing KERNAL SAVE... PASS

Results: 14 passed, 0 failed
```

## Test Suite Structure

```
test/
├── run_tests.sh      # Main test runner script
├── simple.prg        # Basic test program
├── simple.sym        # Symbol file for simple.prg
├── cia_test4.prg     # CIA timer test
├── vic_raster.prg    # VIC raster counter test
├── kernal_load.prg   # KERNAL LOAD test
├── kernal_save.prg   # KERNAL SAVE test
└── data.prg          # Test data file for LOAD test
```

## Writing Test Programs

### PRG File Format

EMU64 loads standard C64 PRG files:
- First 2 bytes: Load address (little-endian)
- Remaining bytes: Program data

### Simple Test Pattern

```asm
    .org $1000

start:
    ; Test code here
    lda #$42
    sta $1050       ; Store result for verification

    brk             ; End test (returns to debugger)

; Result storage
result: .byte 0
```

### Creating PRG Files

If you have an assembler (like xa65 or ca65):
```bash
xa -o test.prg test.asm
```

Or create with Python:
```python
code = [
    0x00, 0x10,      # Load address $1000
    0xa9, 0x42,      # LDA #$42
    0x8d, 0x50, 0x10,# STA $1050
    0x00             # BRK
]
with open('test.prg', 'wb') as f:
    f.write(bytes(code))
```

## Test Runner Script

The `run_tests.sh` script provides two test functions:

### `test_case` - Simple Pass/Fail

```bash
test_case "name" command args...
```

Test passes if command exits with status 0.

### `test_output` - Output Matching

```bash
test_output "name" "expected_text" command args...
```

Test passes if command output contains `expected_text`.

### Example Test Cases

```bash
# Basic execution test
test_output "load prg" "Stopped: BRK" "$EMU64" test/simple.prg -e "run"

# Memory verification
cat > /tmp/test.txt << 'EOF'
run
mem $1050 1
quit
EOF
test_output "result check" "1050: 42" "$EMU64" test/mytest.prg -b /tmp/test.txt

# Register assertion
cat > /tmp/test.txt << 'EOF'
run
assert reg a == $42
quit
EOF
test_output "assert test" "PASS" "$EMU64" test/mytest.prg -b /tmp/test.txt
```

## Automated Testing with Assertions

### Batch File Testing

Create a batch file with assertions:

```
# test_math.txt
run
assert reg a == $10    # Check accumulator
assert reg x == $05    # Check X register
assert mem $0400 == $20  # Check screen position
quit
```

Run:
```bash
./build/emu64 math_test.prg -b test_math.txt
```

Exit code is 0 if all assertions pass, non-zero on failure.

### JSON Mode for CI/CD

```bash
./build/emu64 test.prg --json -e "run"
```

Output:
```json
{"stopped": "BRK", "pc": "0000", "a": "42", "x": "00", "y": "00", "sp": "FA", "p": "24"}
```

Parse with jq:
```bash
result=$(./build/emu64 test.prg --json -e "run" | jq -r '.a')
if [ "$result" = "42" ]; then
    echo "PASS"
else
    echo "FAIL: A=$result"
fi
```

## Testing Specific Features

### CPU Instructions

Test each instruction by setting up state and verifying results:

```asm
; Test ADC with carry
    sec             ; Set carry
    lda #$01
    adc #$01        ; 1 + 1 + carry = 3
    sta result
    brk
```

Verify:
```
run
assert mem result == $03
```

### Memory Operations

```asm
; Test indirect indexed addressing
    lda #$00
    sta $fb
    lda #$04        ; $FB/$FC = $0400
    sta $fc

    lda #$42
    ldy #$05
    sta ($fb),y     ; Store at $0405

    brk
```

Verify:
```
run
assert mem $0405 == $42
```

### CIA Timers

```asm
; Test timer countdown
    lda #$05
    sta $dc04       ; Timer A low = 5
    lda #$00
    sta $dc05       ; Timer A high = 0
    lda #$09        ; One-shot, start
    sta $dc0e

wait:
    lda $dc0d       ; Check ICR
    and #$01        ; Timer A flag?
    beq wait

    sta result      ; Should be $01
    brk
```

### VIC Raster

```asm
; Test raster counter
    lda $d012       ; Read raster
    sta first

    ; Wait some cycles
    ldx #20
delay:
    dex
    bne delay

    lda $d012       ; Read again
    sta second
    brk
```

### KERNAL Routines

```asm
; Test CHROUT
    lda #'H'
    jsr $ffd2       ; CHROUT
    lda #'I'
    jsr $ffd2
    brk
```

Verify output:
```
run
output
```

### File I/O

```asm
; Test LOAD
    lda #8          ; Filename length
    ldx #<filename
    ldy #>filename
    jsr $ffbd       ; SETNAM

    lda #0
    ldx #8
    ldy #0
    jsr $ffba       ; SETLFS

    lda #0          ; Use file's load address
    jsr $ffd5       ; LOAD

    sta result      ; 0 = success
    brk

filename: .text "DATA.PRG"
```

## Debugging Failed Tests

### Verbose Output

Run test manually with inspection:
```bash
./build/emu64 test/failing.prg
> disasm $1000 20   # See the code
> run
> regs              # Check final state
> mem $1050 16      # Check result area
```

### Step Through

```bash
./build/emu64 test/failing.prg
> break $1010       # Break before problem area
> run
> step              # Step through
> regs              # Check each step
```

### Memory Dump

```bash
./build/emu64 test/failing.prg -e "run" -e "mem \$0 256"
```

## Continuous Integration

### GitHub Actions Example

```yaml
name: Tests
on: [push, pull_request]

jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2

      - name: Build
        run: make

      - name: Test
        run: make test
```

### Test Script for CI

```bash
#!/bin/bash
set -e

make clean
make

echo "Running test suite..."
./test/run_tests.sh ./build/emu64

echo "Running additional tests..."
for prg in tests/*.prg; do
    echo "Testing $prg..."
    ./build/emu64 "$prg" -e "run" -e "assert reg a == 0" -e "quit"
done

echo "All tests passed!"
```

## Test Data Files

### Creating Test Data

```python
# Create test data file for LOAD test
data = [
    0x00, 0x20,      # Load address $2000
    0xAA, 0xBB,      # Test data
    0xCC, 0xDD
]
with open('test/data.prg', 'wb') as f:
    f.write(bytes(data))
```

### Symbol Files

Create `test.sym` alongside `test.prg`:
```
al C:1000 .start
al C:1050 .result
al C:1060 .buffer
```

## Best Practices

1. **Isolate tests**: Each test should be self-contained
2. **Document expected results**: Comment what each test verifies
3. **Use meaningful names**: `test_adc_carry.prg` not `test1.prg`
4. **Clean up**: Remove temporary files in test script
5. **Exit codes**: Ensure scripts return non-zero on failure
6. **Deterministic**: Tests should produce same results every run

## Coverage

Current test suite covers:
- CLI help and version
- PRG loading
- JSON output mode
- Symbol file loading
- Disassembly with symbols
- Memory inspection
- Breakpoints
- Single stepping
- Assertions
- CIA timer operation
- VIC raster counter
- KERNAL LOAD routine
- KERNAL SAVE routine

Areas for additional tests:
- All CPU instructions (especially illegals)
- Decimal mode arithmetic
- Interrupt handling
- Page boundary crossing
- Stack operations
- All addressing modes
