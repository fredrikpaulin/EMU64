#!/bin/sh
# EMU64 Test Suite

EMU64="${1:-./build/emu64}"
PASS=0
FAIL=0

test_case() {
    name="$1"
    shift
    echo -n "Testing $name... "
    if "$@" >/dev/null 2>&1; then
        echo "PASS"
        PASS=$((PASS + 1))
    else
        echo "FAIL"
        FAIL=$((FAIL + 1))
    fi
}

test_output() {
    name="$1"
    expected="$2"
    shift 2
    echo -n "Testing $name... "
    output=$("$@" 2>&1)
    if echo "$output" | grep -q "$expected"; then
        echo "PASS"
        PASS=$((PASS + 1))
    else
        echo "FAIL (expected '$expected', got '$output')"
        FAIL=$((FAIL + 1))
    fi
}

# Basic tests
test_case "help" "$EMU64" --help
test_case "version" "$EMU64" --version

# Load and run tests
test_output "load prg" "Stopped: BRK" "$EMU64" test/simple.prg -e "run"
test_output "json output" '"stopped":' "$EMU64" test/simple.prg --json -e "run"

# Symbol tests
test_output "disasm with symbols" "start" "$EMU64" test/simple.prg -e "disasm \$1000 1"
test_output "symbol list" "result" "$EMU64" test/simple.prg -e "sym"

# Memory test
test_output "mem dump" "1000:" "$EMU64" test/simple.prg -e "mem \$1000 16"

# Register test after run
cat > /tmp/emu64_test.txt << 'EOF'
run
assert reg a == 255
quit
EOF
test_output "assert after run" "PASS" "$EMU64" test/simple.prg -b /tmp/emu64_test.txt

# Breakpoint test
cat > /tmp/emu64_test2.txt << 'EOF'
break $1005
run
regs
quit
EOF
test_output "breakpoint" "PC=1005" "$EMU64" test/simple.prg -b /tmp/emu64_test2.txt

# Step test
cat > /tmp/emu64_test3.txt << 'EOF'
step
regs
quit
EOF
test_output "step" "PC=1002" "$EMU64" test/simple.prg -b /tmp/emu64_test3.txt

# CIA timer test (one-shot mode)
# cia_test4.prg: Sets timer A to 5, one-shot mode, waits for underflow
# Result at $1030: $81 (ICR shows timer A interrupt)
# Result at $1031: $00 (ICR cleared on read)
# Result at $1032: $08 (CRA: one-shot bit set, start bit cleared)
cat > /tmp/emu64_cia.txt << 'EOF'
run
mem $1030 3
quit
EOF
test_output "CIA timer" "1030: 81 00 08" "$EMU64" test/cia_test4.prg -b /tmp/emu64_cia.txt

# VIC raster test
# vic_raster.prg: Reads $D012, waits ~2 raster lines, reads again
# Result at $1050: $00 (first raster read)
# Result at $1051: $02 (second raster after ~120 cycles = ~2 lines)
cat > /tmp/emu64_vic.txt << 'EOF'
run
mem $1050 2
quit
EOF
test_output "VIC raster" "1050: 00 02" "$EMU64" test/vic_raster.prg -b /tmp/emu64_vic.txt

# KERNAL LOAD test
# kernal_load.prg: Loads test/data.prg via KERNAL, data appears at $2000
cat > /tmp/emu64_load.txt << 'EOF'
run
mem $2000 4
quit
EOF
test_output "KERNAL LOAD" "2000: AA BB CC DD" "$EMU64" test/kernal_load.prg -b /tmp/emu64_load.txt

# KERNAL SAVE test
# kernal_save.prg: Saves $2000-$2004 (EE FF 11 22) to test/out.prg
rm -f test/out.prg
cat > /tmp/emu64_save.txt << 'EOF'
run
quit
EOF
"$EMU64" test/kernal_save.prg -b /tmp/emu64_save.txt >/dev/null 2>&1
echo -n "Testing KERNAL SAVE... "
if [ -f test/out.prg ]; then
    # Verify contents: should be 00 20 EE FF 11 22
    expected="0020eeff1122"
    actual=$(xxd -p test/out.prg | tr -d '\n')
    if [ "$actual" = "$expected" ]; then
        echo "PASS"
        PASS=$((PASS + 1))
    else
        echo "FAIL (wrong content: $actual)"
        FAIL=$((FAIL + 1))
    fi
    rm -f test/out.prg
else
    echo "FAIL (file not created)"
    FAIL=$((FAIL + 1))
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
rm -f /tmp/emu64_test*.txt /tmp/emu64_cia.txt /tmp/emu64_vic.txt /tmp/emu64_load.txt /tmp/emu64_save.txt

if [ $FAIL -gt 0 ]; then
    exit 1
fi
exit 0
