#!/bin/bash
# Compare tvision-zig examples output against C++ originals
# Both are TUI apps that use the alternate screen buffer.
# We compare by capturing raw terminal output via script(1).

set -e

ZIG_BIN="$(dirname "$0")/../zig-out/bin"
CPP_BIN="/home/jd/tvision-projects/tvision/build"

PASS=0
FAIL=0
SKIP=0

compare_tui() {
    local name="$1"
    local zig_bin="$ZIG_BIN/$name"
    local cpp_bin="$CPP_BIN/$name"

    if [ ! -x "$cpp_bin" ]; then
        # Try examples subdirectory
        cpp_bin="$CPP_BIN/examples/$name/$name"
    fi
    if [ ! -x "$cpp_bin" ]; then
        printf "%-12s SKIP (no C++ binary)\n" "$name"
        SKIP=$((SKIP + 1))
        return
    fi
    if [ ! -x "$zig_bin" ]; then
        printf "%-12s SKIP (no Zig binary)\n" "$name"
        SKIP=$((SKIP + 1))
        return
    fi

    # Capture output via script with fixed terminal size
    local cpp_out="/tmp/tvision_cmp_cpp_$name"
    local zig_out="/tmp/tvision_cmp_zig_$name"

    TERM=xterm-256color COLUMNS=80 LINES=25 \
        script -q -c "echo -ne '\x1b' | timeout 1 '$cpp_bin'" "$cpp_out" >/dev/null 2>&1 || true
    TERM=xterm-256color COLUMNS=80 LINES=25 \
        script -q -c "echo -ne '\x1b' | timeout 1 '$zig_bin'" "$zig_out" >/dev/null 2>&1 || true

    # Compare (skip script header/footer timestamps)
    # Extract just the escape sequences between alternate screen enter/exit
    local cpp_size=$(stat -c%s "$cpp_out" 2>/dev/null || echo 0)
    local zig_size=$(stat -c%s "$zig_out" 2>/dev/null || echo 0)

    if [ "$cpp_size" -eq 0 ] || [ "$zig_size" -eq 0 ]; then
        printf "%-12s SKIP (empty output)\n" "$name"
        SKIP=$((SKIP + 1))
        return
    fi

    # Compare the raw bytes (ignoring first/last lines which contain timestamps)
    if diff <(tail -n +2 "$cpp_out" | head -n -1) <(tail -n +2 "$zig_out" | head -n -1) >/dev/null 2>&1; then
        printf "%-12s PASS\n" "$name"
        PASS=$((PASS + 1))
    else
        printf "%-12s FAIL (output differs)\n" "$name"
        FAIL=$((FAIL + 1))
        # Show first difference
        diff <(tail -n +2 "$cpp_out" | head -n -1 | xxd | head -20) \
             <(tail -n +2 "$zig_out" | head -n -1 | xxd | head -20) | head -10
    fi

    rm -f "$cpp_out" "$zig_out"
}

echo "=== tvision-zig Output Comparison ==="
echo ""

for example in hello palette mmenu tvdemo tvedit tvdir tvforms; do
    compare_tui "$example"
done

echo ""
echo "Results: $PASS passed, $FAIL failed, $SKIP skipped"

if [ "$FAIL" -gt 0 ]; then
    exit 1
fi
