# Testing tvision-zig

Three levels of testing, from fast/simple to thorough/interactive.

## Level 1: Idle-state comparison

```bash
bash test/compare.sh
```

Launches each Zig example and its C++ counterpart, sends Escape to exit immediately, and compares the raw terminal output byte-for-byte. Catches rendering regressions in the initial screen (menu bar, status line, desktop background).

**Fast** (~10 seconds for all 7 examples). Run after every change.

**Limitation**: only tests the idle state — no interaction.

## Level 2: Interactive comparison (compare mode)

```bash
# Build the harness first
zig build test-harness

# Run all interactive tests
bash test/run_pty_tests.sh

# Run a single test
bash test/run_pty_tests.sh hello

# Run the harness directly
./zig-out/bin/pty_harness test/scripts/hello.test ../tvision/build/hello ./zig-out/bin/hello
```

Drives both the C++ original and the Zig port through pseudo-terminals with identical input sequences (keystrokes, mouse clicks, etc.). After each `screenshot` checkpoint, both apps' terminal output is parsed through a VT100 screen emulator into 80×25 character grids, and the grids are compared cell by cell.

**How it works**:

```
  ┌──────────┐   same keys/clicks   ┌──────────┐
  │ C++ app  │ ◄──────────────────── │ Zig app  │
  └────┬─────┘                       └────┬─────┘
       │ PTY output                       │ PTY output
       ▼                                  ▼
  ┌──────────┐                       ┌──────────┐
  │ VT100    │                       │ VT100    │
  │ parser   │                       │ parser   │
  └────┬─────┘                       └────┬─────┘
       │ 80×25 grid                       │ 80×25 grid
       └──────────┐          ┌────────────┘
                  ▼          ▼
              ┌──────────────────┐
              │ cell-by-cell     │
              │ comparison       │
              └──────────────────┘
```

The VT100 parser (`test/vt_screen.zig`) converts escape sequences into a grid of characters with colors. This means two apps that produce visually identical screens will always match, even if they use different escape sequence encodings (e.g. `\x1b[5G` vs `\x1b[1;5H` both move to column 5).

**Use for**: verifying Zig ports match the C++ originals interactively.

## Level 3: Assertion testing (assert mode)

```bash
./zig-out/bin/pty_harness test/scripts/hello_assert.test ./zig-out/bin/hello
```

Drives a **single app** (no C++ reference needed) and checks that specific text appears at specific screen positions after each action.

**How it works**:

```
  ┌──────────┐
  │ Zig app  │
  └────┬─────┘
       │ PTY output
       ▼
  ┌──────────┐
  │ VT100    │
  │ parser   │
  └────┬─────┘
       │ 80×25 grid
       ▼
  ┌──────────────────┐
  │ assert-text      │
  │ row col "text"   │
  │ checks           │
  └──────────────────┘
```

**Use for**: testing Zig-only apps (no C++ counterpart), regression tests, CI.

## Script format

Test scripts are plain text files with one command per line:

```bash
# Input commands
wait 500                          # pause (milliseconds)
key alt-h                         # send a key
type Hello World                  # type literal characters
click 10 5                        # left-click at column 10, row 5
rclick 10 5                       # right-click
drag 10 1 30 1                    # mouse drag from (10,1) to (30,1)
scroll-up 40 12                   # scroll wheel up at position
scroll-down 40 12                 # scroll wheel down

# Checkpoints
screenshot label                  # compare mode: compare parsed screens
assert-text 2 3 "Greeting..."    # assert mode: check text at row, col

# Comments
# this line is ignored
```

### Coordinates

- **Row and column are 0-based**: row 0 is the top line, row 24 is the bottom in a 25-row terminal.
- **Mouse coordinates are 1-based** (xterm protocol): `click 1 1` clicks the top-left cell.
- Terminal size is fixed at 80 columns × 25 rows.

### Available keys

Single characters (`a`, `z`, `1`, etc.), plus:

| Key name | Sequence sent |
|----------|--------------|
| `escape` / `esc` | ESC |
| `enter` / `return` | CR |
| `tab` | TAB |
| `backspace` | DEL |
| `space` | space |
| `up` / `down` / `left` / `right` | arrow keys |
| `home` / `end` | home/end |
| `insert` / `delete` | insert/delete |
| `pageup` / `pagedown` | page up/down |
| `f1` ... `f10` | function keys |
| `alt-a` ... `alt-z` | Alt + letter |
| `alt-f3` | Alt+F3 |
| `ctrl-a` ... `ctrl-c` | Ctrl + letter |
| `ctrl-f5` | Ctrl+F5 |

### Mouse events

Mouse events use the xterm SGR protocol (`\x1b[<button;x;yM/m`), which tvision enables at startup. All coordinate values are 1-based.

- `click x y` — left button press + release
- `rclick x y` — right button press + release
- `drag x1 y1 x2 y2` — press at (x1,y1), motion to (x2,y2), release
- `scroll-up x y` — scroll wheel up
- `scroll-down x y` — scroll wheel down

## Example: testing a hypothetical Zig-only debugger

For an app with no C++ counterpart, use assert mode:

```bash
# test/scripts/debugger.test

wait 500

# Verify the menu bar exists
assert-text 0 2 "File"
assert-text 0 8 "Debug"

# Open Debug menu
key alt-d
wait 300
assert-text 2 9 "Step Into"
assert-text 3 9 "Step Over"

# Step into
key s
wait 500

# Check source view shows current line
assert-text 10 5 "main.zig:42"

# Check status bar
assert-text 24 1 "Stopped at breakpoint"

# Click on a variable in the watch panel
click 60 10
wait 300
assert-text 11 55 "x = 42"

# Exit
key alt-x
wait 200
```

Run it:

```bash
./zig-out/bin/pty_harness test/scripts/debugger.test ./zig-out/bin/my_debugger
```

## Files

```
test/
  compare.sh                     # Level 1: idle-state byte comparison
  pty_harness.zig                # Level 2+3: PTY harness (compare + assert modes)
  vt_screen.zig                  # VT100 parser → 80×25 screen buffer
  run_pty_tests.sh               # Runner for compare-mode tests
  README.md                      # This file
  scripts/
    hello.test                   # Compare: hello idle → menu → dialog → exit
    hello_assert.test            # Assert: hello menu items and dialog content
    palette.test                 # Compare: palette about → palette window
    tvedit.test                  # Compare: tvedit file menu → new editor → type
    tvdemo.test                  # Compare: tvdemo full walkthrough
    tvdemo_colors.test           # Compare: tvdemo color dialog navigation
    tvdemo_colors_assert.test    # Assert: color dialog groups verified
```
