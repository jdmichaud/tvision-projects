#!/bin/bash
# Run PTY-based tests (both compare-mode and assert-mode).
#
# Usage:
#   ./test/run_pty_tests.sh              # run all tests
#   ./test/run_pty_tests.sh hello        # run tests matching "hello"

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
ZIG_BIN="$PROJECT_DIR/zig-out/bin"
CPP_BIN="/home/jd/tvision-projects/tvision/build"
HARNESS="$ZIG_BIN/pty_harness"
SCRIPTS_DIR="$SCRIPT_DIR/scripts"

# Build the harness if needed
if [ ! -x "$HARNESS" ]; then
    echo "Building PTY harness..."
    (cd "$PROJECT_DIR" && zig build test-harness)
fi

PASS=0
FAIL=0
SKIP=0

run_test() {
    local script="$1"
    local name="$(basename "$script" .test)"

    # Assert-mode scripts (name contains "_assert" or no matching C++ binary)
    if [[ "$name" == *_assert* ]] || [[ "$name" == *_inputline* ]] || [[ "$name" == *_editor_api* ]] || [[ "$name" == *_shell* ]]; then
        # Determine which Zig binary to use from the script name
        local zig_name="${name%%_*}"
        local zig_bin="$ZIG_BIN/$zig_name"
        if [ ! -x "$zig_bin" ]; then
            printf "  %-30s SKIP (no binary: %s)\n" "$name" "$zig_name"
            SKIP=$((SKIP + 1))
            return
        fi
        printf "  %-30s " "$name"
        if "$HARNESS" "$script" "$zig_bin" 2>/dev/null; then
            printf "PASS\n"
            PASS=$((PASS + 1))
        else
            printf "FAIL\n"
            FAIL=$((FAIL + 1))
            # Re-run with output visible
            "$HARNESS" "$script" "$zig_bin" 2>&1 | grep -E "FAIL|expected|got" | head -5
        fi
    else
        # Compare-mode: need both C++ and Zig binaries
        local zig_bin="$ZIG_BIN/$name"
        local cpp_bin="$CPP_BIN/$name"
        if [ ! -x "$zig_bin" ]; then
            printf "  %-30s SKIP (no Zig binary)\n" "$name"
            SKIP=$((SKIP + 1))
            return
        fi
        if [ ! -x "$cpp_bin" ]; then
            printf "  %-30s SKIP (no C++ binary)\n" "$name"
            SKIP=$((SKIP + 1))
            return
        fi
        printf "  %-30s " "$name"
        if "$HARNESS" "$script" "$cpp_bin" "$zig_bin" 2>/dev/null; then
            printf "PASS\n"
            PASS=$((PASS + 1))
        else
            printf "FAIL\n"
            FAIL=$((FAIL + 1))
            "$HARNESS" "$script" "$cpp_bin" "$zig_bin" 2>&1 | grep -E "FAIL|row|col" | head -5
        fi
    fi
}

echo "=== PTY Tests ==="

if [ -n "$1" ]; then
    for script in "$SCRIPTS_DIR"/*"$1"*.test; do
        [ -f "$script" ] && run_test "$script"
    done
else
    for script in "$SCRIPTS_DIR"/*.test; do
        run_test "$script"
    done
fi

echo ""
echo "Results: $PASS passed, $FAIL failed, $SKIP skipped"
[ "$FAIL" -eq 0 ] || exit 1
