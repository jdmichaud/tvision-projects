// Turbo Vision Demo - Zig Port
//
// Ported from the classic tvdemo C++ example.
// Uses only the public tvision Zig API (no tv.c.* calls).

const std = @import("std");
const tv = @import("tvision");

// ---------------------------------------------------------------------------
// Custom commands (matching tvcmds.h)
// ---------------------------------------------------------------------------

const cmAboutCmd: u16 = 100;
const cmPuzzleCmd: u16 = 101;
const cmCalendarCmd: u16 = 102;
const cmAsciiCmd: u16 = 103;
const cmCalcCmd: u16 = 104;
const cmTile: u16 = 21; // standard tvision cmTile
const cmCascade: u16 = 22; // standard tvision cmCascade
const cmDosShell: u16 = 55; // standard tvision cmDosShell
const cmFndEventView: u16 = 114;

// Calculator button broadcast command
const cmCalcButton: u16 = 200;

// Key constants not in the shim header (from tvision tkeys.h)
const kbUp: u16 = 0x4800;
const kbDown: u16 = 0x5000;
const kbLeft: u16 = 0x4B00;
const kbRight: u16 = 0x4D00;
const kbHome: u16 = 0x4700;
const kbEnd: u16 = 0x4F00;
const kbShiftDel: u16 = 0x0700;
const kbCtrlIns: u16 = 0x0400;
const kbShiftIns: u16 = 0x0500;
const kbAltF3: u16 = 0x6A00;
const kbCtrlF5: u16 = 0x6200;
const kbAlt0: u16 = 0x8100;

// Event type not exported in public API
const evMouseAuto: u16 = 0x0008;

// Window palettes (from tvision)
const cpCyanWindow = [_]u8{ 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17 };
const cpGrayWindow = [_]u8{ 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };

// ===========================================================================
//  Puzzle
// ===========================================================================

const puzzle_board_start = [16]u8{
    'A', 'B', 'C', 'D',
    'E', 'F', 'G', 'H',
    'I', 'J', 'K', 'L',
    'M', 'N', 'O', ' ',
};

const puzzle_map = [15]u8{
    0, 1, 0, 1,
    1, 0, 1, 0,
    0, 1, 0, 1,
    1, 0, 1,
};

const puzzle_solution = "ABCDEFGHIJKLMNO ";

const cpPuzzlePalette = [_]u8{ 0x06, 0x07 };

var g_puzzle_view: ?*anyopaque = null;
var g_puzzle_board: [4][4]u8 = undefined;
var g_puzzle_moves: i32 = 0;
var g_puzzle_solved: bool = false;

// Simple PRNG (xorshift32) for puzzle scrambling
var g_prng_state: u32 = 12345;

fn prngNext() u32 {
    var x = g_prng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_prng_state = x;
    return x;
}

fn prngSeed() void {
    // Use the address of a stack variable as a seed source
    var dummy: u32 = 0;
    g_prng_state = @as(u32, @truncate(@intFromPtr(&dummy))) ^ 0xDEADBEEF;
    _ = prngNext();
    _ = prngNext();
    _ = prngNext();
}

fn puzzleInit() void {
    prngSeed();
    for (0..4) |i| {
        for (0..4) |j| {
            g_puzzle_board[i][j] = puzzle_board_start[i * 4 + j];
        }
    }
    puzzleScramble();
}

fn puzzleMoveKey(key: u16) void {
    // Find the empty space
    var empty_x: usize = 0;
    var empty_y: usize = 0;
    for (0..4) |i| {
        for (0..4) |j| {
            if (g_puzzle_board[i][j] == ' ') {
                empty_x = j;
                empty_y = i;
            }
        }
    }

    switch (key) {
        kbDown => {
            if (empty_y > 0) {
                g_puzzle_board[empty_y][empty_x] = g_puzzle_board[empty_y - 1][empty_x];
                g_puzzle_board[empty_y - 1][empty_x] = ' ';
                if (g_puzzle_moves < 1000) g_puzzle_moves += 1;
            }
        },
        kbUp => {
            if (empty_y < 3) {
                g_puzzle_board[empty_y][empty_x] = g_puzzle_board[empty_y + 1][empty_x];
                g_puzzle_board[empty_y + 1][empty_x] = ' ';
                if (g_puzzle_moves < 1000) g_puzzle_moves += 1;
            }
        },
        kbRight => {
            if (empty_x > 0) {
                g_puzzle_board[empty_y][empty_x] = g_puzzle_board[empty_y][empty_x - 1];
                g_puzzle_board[empty_y][empty_x - 1] = ' ';
                if (g_puzzle_moves < 1000) g_puzzle_moves += 1;
            }
        },
        kbLeft => {
            if (empty_x < 3) {
                g_puzzle_board[empty_y][empty_x] = g_puzzle_board[empty_y][empty_x + 1];
                g_puzzle_board[empty_y][empty_x + 1] = ' ';
                if (g_puzzle_moves < 1000) g_puzzle_moves += 1;
            }
        },
        else => {},
    }
}

fn puzzleScramble() void {
    g_puzzle_moves = 0;
    g_puzzle_solved = false;
    const keys_arr = [_]u16{ kbUp, kbDown, kbRight, kbLeft };
    var count: u32 = 0;
    while (count <= 500) : (count += 1) {
        puzzleMoveKey(keys_arr[prngNext() % 4]);
    }
    g_puzzle_moves = 0;
}

fn puzzleWinCheck() void {
    for (0..16) |i| {
        if (g_puzzle_board[i / 4][i % 4] != puzzle_solution[i]) return;
    }
    g_puzzle_solved = true;
}

const PuzzleView = tv.View(struct {
    pub fn draw() void {
        const view = g_puzzle_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const color0 = tv.viewGetColor(view, 1);
        var color1 = color0;
        if (!g_puzzle_solved) {
            color1 = tv.viewGetColor(view, 2);
        }

        for (0..4) |i| {
            const y: i16 = @intCast(i);
            buf.moveChar(0, ' ', color0, 18);

            if (i == 1) {
                buf.moveStr(13, "Move", color0);
            }
            if (i == 2) {
                var num_buf: [8]u8 = undefined;
                const num_str = intToStr(g_puzzle_moves, &num_buf);
                buf.moveStr(14, num_str, color0);
            }

            for (0..4) |j| {
                var tmp: [4:0]u8 = .{ ' ', ' ', ' ', 0 };
                tmp[1] = g_puzzle_board[i][j];
                const pos: u16 = @intCast(j * 3);
                if (g_puzzle_board[i][j] == ' ') {
                    buf.moveStr(pos, &tmp, color0);
                } else {
                    const ch = g_puzzle_board[i][j] - 'A';
                    const map_val = if (ch < puzzle_map.len) puzzle_map[ch] else 0;
                    const color = if (map_val != 0) color1 else color0;
                    buf.moveStr(pos, &tmp, color);
                }
            }
            tv.viewWriteLine(view, 0, y, 18, 1, buf);
        }
    }

    pub fn handleEvent(event: *tv.Event) void {
        const view = g_puzzle_view orelse return;

        const what = event.what();

        if (g_puzzle_solved and (what & (tv.cmds.evKeyDown | tv.cmds.evMouseDown)) != 0) {
            puzzleScramble();
            event.clear();
            tv.viewDrawView(view);
            return;
        }

        if (what == tv.cmds.evKeyDown) {
            // event.command() reads message.command which aliases keyDown.keyCode
            const key_code = event.command();
            puzzleMoveKey(key_code);
            event.clear();
            puzzleWinCheck();
            tv.viewDrawView(view);
        }
    }

    pub fn getPalette() []const u8 {
        return &cpPuzzlePalette;
    }
});

fn createPuzzleWindow() ?*anyopaque {
    puzzleInit();

    const PuzzleWindow = tv.Window(struct {});
    const win = PuzzleWindow.init(
        tv.Rect.init(1, 1, 21, 7),
        "Puzzle",
        tv.wnNoNumber,
    );

    win.setFlags(tv.wfMove | tv.wfClose);
    tv.viewSetGrowMode(win.asAnyopaque(), 0);

    const ext = win.getExtent();
    const inner = tv.rectGrow(ext, -1, -1);
    const view = PuzzleView.init(inner);
    g_puzzle_view = view.asAnyopaque();
    tv.viewSetOptions(view.asAnyopaque(), tv.ofSelectable);
    win.insert(view.asAnyopaque());

    return win.asAnyopaque();
}

// ===========================================================================
//  Calendar
// ===========================================================================

const month_names = [_][*:0]const u8{
    "", "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December",
};

const days_in_month = [_]u8{
    0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
};

var g_cal_view: ?*anyopaque = null;
var g_cal_month: i32 = 1;
var g_cal_year: i32 = 2026;
var g_cal_cur_day: i32 = 1;
var g_cal_cur_month: i32 = 1;
var g_cal_cur_year: i32 = 2026;

fn calendarInit() void {
    // Set current date. Since we cannot easily call C time() from Zig without
    // an additional shim, we use the known current date from the session.
    g_cal_year = 2026;
    g_cal_month = 3;
    g_cal_cur_year = 2026;
    g_cal_cur_month = 3;
    g_cal_cur_day = 26;
}

fn dayOfWeek(day: i32, month_arg: i32, year_arg: i32) i32 {
    var m = month_arg;
    var y = year_arg;

    if (m < 3) {
        m += 10;
        y -= 1;
    } else {
        m -= 2;
    }

    const century = @divTrunc(y, 100);
    const yr = @mod(y, 100);
    var dw = @mod(
        @divTrunc(26 * m - 2, 10) + day + yr + @divTrunc(yr, 4) + @divTrunc(century, 4) - 2 * century,
        7,
    );
    if (dw < 0) dw += 7;
    return dw;
}

const CalendarView = tv.View(struct {
    pub fn draw() void {
        const view = g_cal_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const color = tv.viewGetColor(view, 6);
        const bold_color = tv.viewGetColor(view, 7);

        const first_day: i32 = 1 - dayOfWeek(1, g_cal_month, g_cal_year);
        const is_leap = (@mod(g_cal_year, 4) == 0 and g_cal_month == 2);
        const max_days: i32 = @as(i32, days_in_month[@intCast(g_cal_month)]) +
            @as(i32, if (is_leap) 1 else 0);

        // Line 0: month name and year with nav arrows
        {
            var header: [23:0]u8 = undefined;
            @memset(&header, ' ');
            header[22] = 0;

            const name = month_names[@intCast(g_cal_month)];
            const name_len = strLen(name);
            var num_buf: [8]u8 = undefined;
            const year_str_z = intToStr(g_cal_year, &num_buf);
            const year_len = strLen(year_str_z);

            // Center month name + year in 14-char area
            const total_len = name_len + 1 + year_len;
            const start = if (14 > total_len) (14 - total_len) / 2 else 0;
            var pos: usize = start;
            for (0..name_len) |ci| {
                if (pos < 22) {
                    header[pos] = name[ci];
                    pos += 1;
                }
            }
            if (pos < 22) {
                header[pos] = ' ';
                pos += 1;
            }
            for (0..year_len) |ci| {
                if (pos < 22) {
                    header[pos] = year_str_z[ci];
                    pos += 1;
                }
            }
            // Navigation arrows
            header[15] = 0x1E; // up triangle
            header[17] = ' ';
            header[18] = 0x1F; // down triangle

            buf.moveChar(0, ' ', color, 22);
            buf.moveStr(0, &header, color);
            tv.viewWriteLine(view, 0, 0, 22, 1, buf);
        }

        // Line 1: day-of-week headers
        buf.moveChar(0, ' ', color, 22);
        buf.moveStr(0, "Su Mo Tu We Th Fr Sa", color);
        tv.viewWriteLine(view, 0, 1, 22, 1, buf);

        // Lines 2-7: calendar grid
        var current: i32 = first_day;
        for (1..7) |row| {
            buf.moveChar(0, ' ', color, 22);
            for (0..7) |col| {
                const col_pos: u16 = @intCast(col * 3);
                if (current < 1 or current > max_days) {
                    buf.moveStr(col_pos, "   ", color);
                } else {
                    var day_str: [4:0]u8 = .{ ' ', ' ', ' ', 0 };
                    if (current >= 10) {
                        day_str[0] = @intCast(@as(u32, @intCast(@divTrunc(current, 10))) + '0');
                    }
                    day_str[1] = @intCast(@as(u32, @intCast(@mod(current, 10))) + '0');
                    const use_color = if (g_cal_year == g_cal_cur_year and
                        g_cal_month == g_cal_cur_month and
                        current == g_cal_cur_day)
                        bold_color
                    else
                        color;
                    buf.moveStr(col_pos, &day_str, use_color);
                }
                current += 1;
            }
            tv.viewWriteLine(view, 0, @intCast(row + 1), 22, 1, buf);
        }
    }

    pub fn handleEvent(event: *tv.Event) void {
        const view = g_cal_view orelse return;
        if (!tv.viewGetState(view, tv.sfSelected)) return;

        const what = event.what();

        if (what == tv.cmds.evKeyDown) {
            const key_code = event.command();
            const char_code: u8 = @truncate(key_code);

            if (char_code == '+' or key_code == kbDown) {
                g_cal_month += 1;
                if (g_cal_month > 12) {
                    g_cal_year += 1;
                    g_cal_month = 1;
                }
                tv.viewDrawView(view);
            } else if (char_code == '-' or key_code == kbUp) {
                g_cal_month -= 1;
                if (g_cal_month < 1) {
                    g_cal_year -= 1;
                    g_cal_month = 12;
                }
                tv.viewDrawView(view);
            }
        }
    }
});

fn createCalendarWindow() ?*anyopaque {
    calendarInit();

    const CalendarWindow = tv.Window(struct {
        pub fn getPalette() []const u8 {
            return &cpCyanWindow;
        }
    });
    const win = CalendarWindow.init(
        tv.Rect.init(1, 1, 23, 11),
        "Calendar",
        tv.wnNoNumber,
    );

    win.setFlags(tv.wfMove | tv.wfClose);
    tv.viewSetGrowMode(win.asAnyopaque(), 0);

    const ext = win.getExtent();
    const inner = tv.rectGrow(ext, -1, -1);
    const view = CalendarView.init(inner);
    g_cal_view = view.asAnyopaque();
    tv.viewSetOptions(view.asAnyopaque(), tv.ofSelectable);
    tv.viewSetEventMask(
        view.asAnyopaque(),
        tv.cmds.evMouseDown | evMouseAuto | tv.cmds.evKeyDown,
    );
    win.insert(view.asAnyopaque());

    return win.asAnyopaque();
}

// ===========================================================================
//  Calculator
// ===========================================================================

const DISPLAYLEN = 25;

const CalcState = enum { first, valid, err };

const cpCalcPalette = [_]u8{0x13};

var g_calc_view: ?*anyopaque = null;
var g_calc_status: CalcState = .first;
var g_calc_number: [DISPLAYLEN + 1]u8 = undefined;
var g_calc_number_len: usize = 0;
var g_calc_sign: u8 = ' ';
var g_calc_operate: u8 = '=';
var g_calc_operand: f64 = 0;

// Store button pointers for identifying which button was clicked
var g_calc_buttons: [20]?*anyopaque = [_]?*anyopaque{null} ** 20;
const calc_key_chars = [20]u8{
    'C',  0x1B, '%',  0xF1,
    '7',  '8',  '9',  '/',
    '4',  '5',  '6',  '*',
    '1',  '2',  '3',  '-',
    '0',  '.',  '=',  '+',
};
const calc_key_titles = [20][*:0]const u8{
    "C",   "\x1B", "%",   "\xF1",
    "7",   "8",    "9",   "/",
    "4",   "5",    "6",   "*",
    "1",   "2",    "3",   "-",
    "0",   ".",    "=",   "+",
};

fn calcClear() void {
    g_calc_status = .first;
    g_calc_number[0] = '0';
    g_calc_number[1] = 0;
    g_calc_number_len = 1;
    g_calc_sign = ' ';
    g_calc_operate = '=';
    g_calc_operand = 0;
}

fn calcError() void {
    g_calc_status = .err;
    const err_str = "Error";
    @memcpy(g_calc_number[0..err_str.len], err_str);
    g_calc_number[err_str.len] = 0;
    g_calc_number_len = err_str.len;
    g_calc_sign = ' ';
}

fn calcGetDisplay() f64 {
    var result: f64 = 0;
    var decimal_place: f64 = 0;
    var has_decimal = false;

    for (0..g_calc_number_len) |ci| {
        const ch = g_calc_number[ci];
        if (ch == 0) break;
        if (ch == '.') {
            has_decimal = true;
            decimal_place = 0.1;
        } else if (ch >= '0' and ch <= '9') {
            if (has_decimal) {
                result += @as(f64, @floatFromInt(ch - '0')) * decimal_place;
                decimal_place *= 0.1;
            } else {
                result = result * 10.0 + @as(f64, @floatFromInt(ch - '0'));
            }
        }
    }
    return result;
}

fn calcSetDisplay(r_arg: f64) void {
    var r = r_arg;
    if (r < 0.0) {
        g_calc_sign = '-';
        r = -r;
    } else {
        g_calc_sign = ' ';
    }

    if (r == 0.0) {
        g_calc_number[0] = '0';
        g_calc_number[1] = 0;
        g_calc_number_len = 1;
        return;
    }

    // Format the number: integer part + optional fractional part
    const scale: f64 = 1e9;
    const scaled: u64 = @intFromFloat(r * scale + 0.5);
    const int_part: u64 = scaled / @as(u64, @intFromFloat(scale));
    var frac_part: u64 = scaled % @as(u64, @intFromFloat(scale));

    var pos: usize = 0;
    var temp: [32]u8 = undefined;

    // Integer part
    var int_val = int_part;
    if (int_val == 0) {
        temp[pos] = '0';
        pos += 1;
    } else {
        var digits: [20]u8 = undefined;
        var d: usize = 0;
        while (int_val > 0) {
            digits[d] = @intCast(int_val % 10 + '0');
            int_val /= 10;
            d += 1;
        }
        while (d > 0) {
            d -= 1;
            if (pos < 20) {
                temp[pos] = digits[d];
                pos += 1;
            }
        }
    }

    // Fractional part (strip trailing zeros)
    if (frac_part > 0) {
        while (frac_part > 0 and frac_part % 10 == 0) {
            frac_part /= 10;
        }
        if (pos < 20) {
            temp[pos] = '.';
            pos += 1;
        }
        var frac_digits: [20]u8 = undefined;
        var fd: usize = 0;
        while (frac_part > 0) {
            frac_digits[fd] = @intCast(frac_part % 10 + '0');
            frac_part /= 10;
            fd += 1;
        }
        while (fd > 0) {
            fd -= 1;
            if (pos < 20) {
                temp[pos] = frac_digits[fd];
                pos += 1;
            }
        }
    }

    if (pos > DISPLAYLEN) {
        calcError();
    } else {
        @memcpy(g_calc_number[0..pos], temp[0..pos]);
        g_calc_number[pos] = 0;
        g_calc_number_len = pos;
    }
}

fn calcCheckFirst() void {
    if (g_calc_status == .first) {
        g_calc_status = .valid;
        g_calc_number[0] = '0';
        g_calc_number[1] = 0;
        g_calc_number_len = 1;
        g_calc_sign = ' ';
    }
}

fn toUpper(ch: u8) u8 {
    if (ch >= 'a' and ch <= 'z') return ch - 32;
    return ch;
}

fn calcKey(key_arg: u8) void {
    const key = toUpper(key_arg);

    if (g_calc_status == .err and key != 'C') return;

    switch (key) {
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9' => {
            calcCheckFirst();
            if (g_calc_number_len < 15) {
                if (g_calc_number_len == 1 and g_calc_number[0] == '0') {
                    g_calc_number[0] = key;
                } else {
                    g_calc_number[g_calc_number_len] = key;
                    g_calc_number_len += 1;
                    g_calc_number[g_calc_number_len] = 0;
                }
            }
        },
        '.' => {
            calcCheckFirst();
            var has_dot = false;
            for (0..g_calc_number_len) |ci| {
                if (g_calc_number[ci] == '.') {
                    has_dot = true;
                    break;
                }
            }
            if (!has_dot) {
                g_calc_number[g_calc_number_len] = '.';
                g_calc_number_len += 1;
                g_calc_number[g_calc_number_len] = 0;
            }
        },
        8, 27 => { // Backspace, Escape
            calcCheckFirst();
            if (g_calc_number_len == 1) {
                g_calc_number[0] = '0';
            } else {
                g_calc_number_len -= 1;
                g_calc_number[g_calc_number_len] = 0;
            }
        },
        '_', 0xF1 => { // +/- toggle
            g_calc_sign = if (g_calc_sign == ' ') '-' else ' ';
        },
        '+', '-', '*', '/', '=', '%', 13 => {
            if (g_calc_status == .valid) {
                g_calc_status = .first;
                var r = calcGetDisplay();
                if (g_calc_sign == '-') r = -r;
                if (key == '%') {
                    if (g_calc_operate == '+' or g_calc_operate == '-')
                        r = (g_calc_operand * r) / 100.0
                    else
                        r /= 100.0;
                }
                switch (g_calc_operate) {
                    '+' => calcSetDisplay(g_calc_operand + r),
                    '-' => calcSetDisplay(g_calc_operand - r),
                    '*' => calcSetDisplay(g_calc_operand * r),
                    '/' => {
                        if (r == 0)
                            calcError()
                        else
                            calcSetDisplay(g_calc_operand / r);
                    },
                    else => {},
                }
            }
            g_calc_operate = key;
            var disp = calcGetDisplay();
            if (g_calc_sign == '-') disp = -disp;
            g_calc_operand = disp;
        },
        'C' => calcClear(),
        else => {},
    }
}

const CalcDisplay = tv.View(struct {
    pub fn draw() void {
        const view = g_calc_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const color = tv.viewGetColor(view, 1);
        const size = tv.viewGetSize(view);
        const w: u16 = @intCast(size.x);

        buf.moveChar(0, ' ', color, w);

        // Right-align the number with sign
        const num_len = g_calc_number_len;
        const indent: u16 = if (w > num_len + 2) @intCast(w - num_len - 2) else 0;
        buf.moveChar(indent, g_calc_sign, color, 1);

        var display_str: [DISPLAYLEN + 1:0]u8 = undefined;
        @memcpy(display_str[0..num_len], g_calc_number[0..num_len]);
        display_str[num_len] = 0;
        buf.moveStr(indent + 1, &display_str, color);

        tv.viewWriteLine(view, 0, 0, @intCast(size.x), 1, buf);
    }

    pub fn handleEvent(event: *tv.Event) void {
        const view = g_calc_view orelse return;

        const what = event.what();

        switch (what) {
            tv.cmds.evKeyDown => {
                const char_code: u8 = @truncate(event.command());
                calcKey(char_code);
                event.clear();
                tv.viewDrawView(view);
            },
            tv.cmds.evBroadcast => {
                if (event.command() == cmCalcButton) {
                    // Identify which button was clicked via info pointer
                    const info_ptr = getEventInfoPtr(@ptrCast(event));
                    for (0..20) |bi| {
                        if (g_calc_buttons[bi] == info_ptr) {
                            calcKey(calc_key_chars[bi]);
                            event.clear();
                            tv.viewDrawView(view);
                            break;
                        }
                    }
                }
            },
            else => {},
        }
    }

    pub fn getPalette() []const u8 {
        return &cpCalcPalette;
    }
});

fn createCalculatorDialog() ?*anyopaque {
    calcClear();

    const d = tv.Dialog.init(tv.Rect.init(5, 3, 29, 18), "Calculator");

    tv.viewSetOptions(d.ptr, tv.ofFirstClick);

    // Create 20 calculator buttons (4 columns x 5 rows)
    for (0..20) |bi| {
        const x: i32 = @as(i32, @intCast(bi % 4)) * 5 + 2;
        const y: i32 = @as(i32, @intCast(bi / 4)) * 2 + 4;
        const button = tv.Button.init(
            tv.Rect.init(x, y, x + 5, y + 2),
            calc_key_titles[bi],
            cmCalcButton,
            tv.cmds.bfNormal | tv.cmds.bfBroadcast,
        );
        g_calc_buttons[bi] = button;
        d.insert(button);
    }

    // Calculator display (inserted last so it gets focus)
    const disp_view = CalcDisplay.init(tv.Rect.init(3, 2, 21, 3));
    g_calc_view = disp_view.asAnyopaque();
    tv.viewSetOptions(disp_view.asAnyopaque(), tv.ofSelectable);
    tv.viewSetEventMask(
        disp_view.asAnyopaque(),
        tv.cmds.evKeyDown | tv.cmds.evBroadcast,
    );
    d.insert(disp_view.asAnyopaque());

    return d.ptr;
}

// ===========================================================================
//  ASCII Table
// ===========================================================================

var g_ascii_table_view: ?*anyopaque = null;
var g_ascii_report_view: ?*anyopaque = null;
var g_ascii_cursor_x: i32 = 0;
var g_ascii_cursor_y: i32 = 0;
var g_ascii_char: u8 = 0;

const AsciiTable = tv.View(struct {
    pub fn draw() void {
        const view = g_ascii_table_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const color = tv.viewGetColor(view, 6);
        const size = tv.viewGetSize(view);

        var y: i16 = 0;
        while (y < size.y) : (y += 1) {
            buf.moveChar(0, ' ', color, @intCast(size.x));
            var x: i16 = 0;
            while (x < size.x) : (x += 1) {
                const ch: u8 = @intCast(
                    @as(u32, @intCast(32 * @as(u32, @intCast(y)) + @as(u32, @intCast(x)))),
                );
                buf.moveChar(@intCast(x), ch, color, 1);
            }
            tv.viewWriteLine(view, 0, y, @intCast(size.x), 1, buf);
        }
        tv.viewShowCursor(view);
    }

    pub fn handleEvent(event: *tv.Event) void {
        const view = g_ascii_table_view orelse return;

        const what = event.what();
        const size = tv.viewGetSize(view);

        if (what == tv.cmds.evKeyDown) {
            const key_code = event.command();
            const char_code: u8 = @truncate(key_code);

            switch (key_code) {
                kbHome => {
                    g_ascii_cursor_x = 0;
                    g_ascii_cursor_y = 0;
                },
                kbEnd => {
                    g_ascii_cursor_x = size.x - 1;
                    g_ascii_cursor_y = size.y - 1;
                },
                kbUp => {
                    if (g_ascii_cursor_y > 0) g_ascii_cursor_y -= 1;
                },
                kbDown => {
                    if (g_ascii_cursor_y < size.y - 1) g_ascii_cursor_y += 1;
                },
                kbLeft => {
                    if (g_ascii_cursor_x > 0) g_ascii_cursor_x -= 1;
                },
                kbRight => {
                    if (g_ascii_cursor_x < size.x - 1) g_ascii_cursor_x += 1;
                },
                else => {
                    if (char_code > 0) {
                        g_ascii_cursor_x = @mod(@as(i32, char_code), 32);
                        g_ascii_cursor_y = @divTrunc(@as(i32, char_code), 32);
                    }
                },
            }

            tv.viewSetCursor(view, g_ascii_cursor_x, g_ascii_cursor_y);
            asciiCharFocused();
            event.clear();
        }
    }
});

fn asciiCharFocused() void {
    g_ascii_char = @intCast(
        @as(u32, @intCast(g_ascii_cursor_x)) + 32 * @as(u32, @intCast(g_ascii_cursor_y)),
    );
    // Directly update the report view since both are in the same window
    if (g_ascii_report_view) |rv| {
        tv.viewDrawView(rv);
    }
}

const AsciiReport = tv.View(struct {
    pub fn draw() void {
        const view = g_ascii_report_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const color = tv.viewGetColor(view, 6);

        var str: [33:0]u8 = undefined;
        @memset(&str, ' ');
        str[32] = 0;

        // "  Char: X Decimal: DDD Hex HH     "
        const prefix = "  Char: ";
        @memcpy(str[0..prefix.len], prefix);
        str[prefix.len] = if (g_ascii_char == 0) ' ' else g_ascii_char;

        const dec_prefix = " Decimal: ";
        @memcpy(str[9 .. 9 + dec_prefix.len], dec_prefix);

        const dec_val: u32 = g_ascii_char;
        str[19] = @intCast(dec_val / 100 + '0');
        str[20] = @intCast((dec_val / 10) % 10 + '0');
        str[21] = @intCast(dec_val % 10 + '0');

        const hex_prefix = " Hex ";
        @memcpy(str[22 .. 22 + hex_prefix.len], hex_prefix);

        const hex_chars = "0123456789ABCDEF";
        str[27] = hex_chars[dec_val >> 4];
        str[28] = hex_chars[dec_val & 0x0F];

        buf.moveStr(0, &str, color);
        tv.viewWriteLine(view, 0, 0, 32, 1, buf);
    }
});

fn createAsciiChartWindow() ?*anyopaque {
    g_ascii_cursor_x = 0;
    g_ascii_cursor_y = 0;
    g_ascii_char = 0;

    const AsciiWindow = tv.Window(struct {
        pub fn getPalette() []const u8 {
            return &cpGrayWindow;
        }
    });
    const win = AsciiWindow.init(
        tv.Rect.init(0, 0, 34, 12),
        "ASCII Chart",
        tv.wnNoNumber,
    );

    win.setFlags(tv.wfMove | tv.wfClose);
    tv.viewSetGrowMode(win.asAnyopaque(), 0);

    const ext = win.getExtent();
    const inner = tv.rectGrow(ext, -1, -1);

    // Report view at the bottom
    const report_r = tv.Rect.init(inner.a.x, inner.b.y - 1, inner.b.x, inner.b.y);
    const report = AsciiReport.init(report_r);
    g_ascii_report_view = report.asAnyopaque();
    tv.viewSetOptions(report.asAnyopaque(), tv.ofFramed);
    tv.viewSetEventMask(report.asAnyopaque(), tv.cmds.evBroadcast);
    win.insert(report.asAnyopaque());

    // Table view above the report
    const table_r = tv.Rect.init(inner.a.x, inner.a.y, inner.b.x, inner.b.y - 2);
    const table = AsciiTable.init(table_r);
    g_ascii_table_view = table.asAnyopaque();
    tv.viewSetOptions(
        table.asAnyopaque(),
        tv.ofFramed | tv.ofSelectable,
    );
    tv.viewSetEventMask(table.asAnyopaque(), tv.cmds.evKeyDown);
    win.insert(table.asAnyopaque());

    return win.asAnyopaque();
}

// ===========================================================================
//  Event Viewer
// ===========================================================================

var g_event_viewer_win: ?*anyopaque = null;
var g_event_viewer_terminal: ?tv.Terminal = null;
var g_event_viewer_stopped: bool = false;
var g_event_count: u32 = 0;

const EventViewerWindow = tv.Window(struct {
    pub fn handleEvent(event: *tv.Event) void {
        // Respond to cmFndEventView broadcast so the app can find us
        if (event.what() == tv.cmds.evBroadcast and event.command() == cmFndEventView) {
            event.clear(); // "I'm here" - clears event to signal presence
        }
    }
});

fn createEventViewer() void {
    const desk = tv.desktop();
    const extent = tv.windowGetExtent(desk.ptr);
    var win = EventViewerWindow.init(
        tv.Rect.init(extent.a.x, extent.a.y, extent.b.x, extent.b.y),
        "Event Viewer",
        0,
    );
    g_event_viewer_win = win.asAnyopaque();

    // Create scrollbar + terminal inside the window
    const vsb = tv.windowStandardScrollBar(
        win.asAnyopaque(),
        tv.ScrollBar.sbVertical | tv.ScrollBar.sbHandleKeyboard,
    );
    const inner = tv.rectGrow(win.getExtent(), -1, -1);
    const terminal = tv.Terminal.init(inner, null, vsb, 0x0F00);
    g_event_viewer_terminal = terminal;
    win.insert(terminal.asAnyopaque());

    tv.viewSetOptions(win.asAnyopaque(), tv.ofTileable);
    desk.insert(win.asAnyopaque());
    g_event_viewer_stopped = false;
    g_event_count = 0;
}

fn eventViewer() void {
    // Check if viewer already exists via broadcast
    if (tv.message(tv.desktop().ptr, tv.cmds.evBroadcast, cmFndEventView, null)) |_| {
        // Toggle stopped state
        g_event_viewer_stopped = !g_event_viewer_stopped;
    } else {
        // Create new viewer
        createEventViewer();
    }
}

var g_event_viewer_printing: bool = false;

fn eventViewerPrint(what: u16, cmd: u16) void {
    if (g_event_viewer_stopped) return;
    if (g_event_viewer_win == null) return;
    // Prevent re-entrancy (writing to terminal can trigger more events)
    if (g_event_viewer_printing) return;
    g_event_viewer_printing = true;
    defer g_event_viewer_printing = false;
    const terminal = g_event_viewer_terminal orelse return;
    g_event_count += 1;

    var buf: [128]u8 = undefined;
    const event_type: []const u8 = switch (what) {
        tv.cmds.evMouseDown => "evMouseDown",
        0x0002 => "evMouseUp",
        0x0004 => "evMouseMove",
        0x0008 => "evMouseAuto",
        tv.cmds.evKeyDown => "evKeyDown",
        tv.cmds.evCommand => "evCommand",
        tv.cmds.evBroadcast => "evBroadcast",
        else => "other",
    };

    const line = std.fmt.bufPrint(&buf, "#{d}: {s} cmd={d}\r\n", .{
        g_event_count,
        event_type,
        cmd,
    }) catch return;
    terminal.write(line);
}

// ===========================================================================
//  Application
// ===========================================================================

const cmOpenCmd: u16 = 105;
const cmChDirCmd: u16 = 106;
const cmMouseCmd: u16 = 108;
const cmColorCmd: u16 = 109;
const cmSaveCmd: u16 = 110;
const cmRestoreCmd: u16 = 111;
const cmEventViewCmd: u16 = 112;
const cmChBackground: u16 = 113;

const TVDemoApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.what() == tv.cmds.evCommand) {
            switch (event.command()) {
                cmAboutCmd => {
                    aboutDlgBox();
                    event.clear();
                },
                cmCalendarCmd => {
                    openCalendar();
                    event.clear();
                },
                cmAsciiCmd => {
                    openAsciiTable();
                    event.clear();
                },
                cmCalcCmd => {
                    openCalculator();
                    event.clear();
                },
                cmPuzzleCmd => {
                    openPuzzle();
                    event.clear();
                },
                cmOpenCmd => {
                    openFile();
                    event.clear();
                },
                cmChDirCmd => {
                    changeDir();
                    event.clear();
                },
                cmColorCmd => {
                    colors();
                    event.clear();
                },
                cmMouseCmd => {
                    mouse();
                    event.clear();
                },
                cmChBackground => {
                    // Background pattern change (not yet implemented)
                    _ = tv.messageBox("Background change not available in Zig version.", tv.mfInformation | tv.mfOKButton);
                    event.clear();
                },
                cmEventViewCmd => {
                    eventViewer();
                    event.clear();
                },
                cmDosShell => {
                    tv.appDosShell();
                    event.clear();
                },
                cmSaveCmd => {
                    _ = tv.messageBox("Desktop save not available in Zig version.", tv.mfInformation | tv.mfOKButton);
                    event.clear();
                },
                cmRestoreCmd => {
                    _ = tv.messageBox("Desktop restore not available in Zig version.", tv.mfInformation | tv.mfOKButton);
                    event.clear();
                },
                cmTile => {
                    tv.appTile();
                    event.clear();
                },
                cmCascade => {
                    tv.appCascade();
                    event.clear();
                },
                else => {},
            }
        }
    }

    pub fn getEvent(event: *tv.Event) void {
        // Log events to the event viewer (like C++ TVDemo::getEvent)
        const what = event.what();
        if (what != tv.cmds.evNothing) {
            eventViewerPrint(what, event.command());
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        // System menu
        const sub1 = tv.SubMenu.initWithHelp("~\xF0~", tv.keys.kbNoKey, tv.cmds.hcNoContext)
            .item("~A~bout...", cmAboutCmd, tv.keys.kbNoKey)
            .line()
            .item("~P~uzzle", cmPuzzleCmd, tv.keys.kbNoKey)
            .item("Ca~l~endar", cmCalendarCmd, tv.keys.kbNoKey)
            .item("Ascii ~T~able", cmAsciiCmd, tv.keys.kbNoKey)
            .item("~C~alculator", cmCalcCmd, tv.keys.kbNoKey)
            .line()
            .item("~E~vent Viewer", cmEventViewCmd, tv.keys.kbNoKey);

        // File menu
        const sub2 = tv.SubMenu.init("~F~ile", tv.keys.kbAltF)
            .itemWithHint("~O~pen...", cmOpenCmd, tv.keys.kbF3, "F3")
            .item("~C~hange Dir...", cmChDirCmd, tv.keys.kbNoKey)
            .line()
            .item("~D~OS Shell", cmDosShell, tv.keys.kbNoKey)
            .line()
            .itemWithHint("E~x~it", tv.cmds.cmQuit, tv.keys.kbAltX, "Alt-X");

        // Windows menu
        const sub3 = tv.SubMenu.init("~W~indows", tv.keys.kbAltW)
            .itemWithHint("~R~esize/move", tv.cmds.cmResize, kbCtrlF5, "Ctrl-F5")
            .itemWithHint("~Z~oom", tv.cmds.cmZoom, tv.keys.kbF5, "F5")
            .itemWithHint("~N~ext", tv.cmds.cmNext, tv.keys.kbF6, "F6")
            .itemWithHint("~C~lose", tv.cmds.cmClose, kbAltF3, "Alt-F3")
            .item("~T~ile", cmTile, tv.keys.kbNoKey)
            .item("C~a~scade", cmCascade, tv.keys.kbNoKey);

        // Options menu
        const sub4 = tv.SubMenu.init("~O~ptions", tv.keys.kbAltO)
            .item("~M~ouse...", cmMouseCmd, tv.keys.kbNoKey)
            .item("~C~olors...", cmColorCmd, tv.keys.kbNoKey)
            .item("~B~ackground...", cmChBackground, tv.keys.kbNoKey)
            .line()
            .item("~S~ave desktop", cmSaveCmd, tv.keys.kbNoKey)
            .item("~R~etrieve desktop", cmRestoreCmd, tv.keys.kbNoKey);

        return sub1.chain(sub2).chain(sub3).chain(sub4).menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~F1~ Help", tv.keys.kbF1, tv.cmds.cmHelp)
            .item("~Alt-X~ Exit", tv.keys.kbAltX, tv.cmds.cmQuit)
            .item(null, kbShiftDel, tv.cmds.cmCut)
            .item(null, kbCtrlIns, tv.cmds.cmCopy)
            .item(null, kbShiftIns, tv.cmds.cmPaste)
            .item(null, kbAltF3, tv.cmds.cmClose)
            .item(null, tv.keys.kbF10, tv.cmds.cmMenu)
            .item(null, tv.keys.kbF5, tv.cmds.cmZoom)
            .item(null, kbCtrlF5, tv.cmds.cmResize)
            .statusLine(r.bottomRow());
    }
});

// ---------------------------------------------------------------------------
// About dialog
// ---------------------------------------------------------------------------

fn aboutDlgBox() void {
    const d = tv.Dialog.init(tv.Rect.init(0, 0, 39, 13), "About");
    d.insert(tv.StaticText.init(
        tv.Rect.init(9, 2, 30, 9),
        "\x03Turbo Vision Demo\n\n" ++
            "\x03Zig Version\n\n" ++
            "\x03Copyright (c) 1994\n\n" ++
            "\x03Borland International",
    ));
    d.insert(tv.Button.init(
        tv.Rect.init(14, 10, 26, 12),
        " OK",
        tv.cmds.cmOK,
        tv.cmds.bfDefault,
    ));
    tv.viewSetOptions(d.ptr, tv.ofCentered);
    _ = tv.appExecView(d.asView());
    d.destroy();
}

// ---------------------------------------------------------------------------
// Window openers
// ---------------------------------------------------------------------------

fn openPuzzle() void {
    if (createPuzzleWindow()) |win| {
        tv.desktop().insert(win);
    }
}

fn openCalendar() void {
    if (createCalendarWindow()) |win| {
        tv.desktop().insert(win);
    }
}

fn openCalculator() void {
    if (createCalculatorDialog()) |dlg| {
        tv.desktop().insert(dlg);
    }
}

fn openAsciiTable() void {
    if (createAsciiChartWindow()) |win| {
        tv.desktop().insert(win);
    }
}

// ===========================================================================
//  Utility functions
// ===========================================================================

fn strLen(s: [*:0]const u8) usize {
    var len: usize = 0;
    while (s[len] != 0) : (len += 1) {}
    return len;
}

fn intToStr(val: i32, buf: *[8]u8) [*:0]const u8 {
    var v: u32 = if (val < 0) @intCast(-val) else @intCast(val);
    var pos: usize = 7;
    buf[7] = 0;

    if (v == 0) {
        pos -= 1;
        buf[pos] = '0';
    } else {
        while (v > 0 and pos > 0) {
            pos -= 1;
            buf[pos] = @intCast(v % 10 + '0');
            v /= 10;
        }
        if (val < 0 and pos > 0) {
            pos -= 1;
            buf[pos] = '-';
        }
    }

    return @ptrCast(&buf[pos]);
}

/// Extract the info pointer from a TEvent's message union.
///
/// TEvent layout on 64-bit Linux:
///   offset  0: what (u16)
///   offset  8: union start (aligned to pointer size)
///              message.command (u16) at +0
///              message.infoPtr (*anyopaque) at +8 (aligned to 8)
/// So infoPtr is at absolute offset 16.
fn getEventInfoPtr(event_opaque: *anyopaque) ?*anyopaque {
    const bytes: [*]const u8 = @ptrCast(event_opaque);
    const ptr_bytes = bytes + 16;
    const ptr_ptr: *const ?*anyopaque = @ptrCast(@alignCast(ptr_bytes));
    return ptr_ptr.*;
}

// ---------------------------------------------------------------------------
// File viewer (Open)
// ---------------------------------------------------------------------------

fn openFile() void {
    const fdlg = tv.FileDialog.init("*.*", "Open a File", "~N~ame", tv.FileDialog.fdOpenButton, 0);
    if (fdlg) |dlg| {
        const result = tv.appExecView(dlg.asView());
        if (result != tv.cmds.cmCancel) {
            var filename: [256]u8 = undefined;
            const name_slice = dlg.getFileName(&filename);
            // Ensure null termination for the C API
            if (name_slice.len < filename.len) {
                filename[name_slice.len] = 0;
            }
            const name_ptr: [*:0]const u8 = @ptrCast(filename[0..name_slice.len :0]);
            if (tv.FileWindow.init(name_ptr)) |w| {
                tv.desktop().insert(w);
            }
        }
        dlg.destroy();
    }
}

// ---------------------------------------------------------------------------
// Change directory
// ---------------------------------------------------------------------------

fn changeDir() void {
    if (tv.ChDirDialog.init(0, 0)) |dlg| {
        _ = tv.appExecView(dlg.asView());
        dlg.destroy();
    }
}

// ---------------------------------------------------------------------------
// Color dialog
// ---------------------------------------------------------------------------

fn colors() void {
    // Build color groups matching the C++ original (tvdemo2.cpp)

    // Group 1: Desktop + Menus
    const g1 = tv.ColorGroup.init("Desktop")
        .addItem(tv.ColorItem.init("Color", 1));

    const menu_items = tv.ColorItem.init("Normal", 2)
        .chain(tv.ColorItem.init("Disabled", 3))
        .chain(tv.ColorItem.init("Shortcut", 4))
        .chain(tv.ColorItem.init("Selected", 5))
        .chain(tv.ColorItem.init("Selected disabled", 6))
        .chain(tv.ColorItem.init("Shortcut selected", 7));

    const g2 = tv.ColorGroup.init("Menus")
        .addItem(menu_items);

    // Group 2: Dialogs/Calc (items 33-61)
    const dlg_items1 = tv.ColorItem.init("Frame/background", 33)
        .chain(tv.ColorItem.init("Frame icons", 34))
        .chain(tv.ColorItem.init("Scroll bar page", 35))
        .chain(tv.ColorItem.init("Scroll bar icons", 36))
        .chain(tv.ColorItem.init("Static text", 37))
        .chain(tv.ColorItem.init("Label normal", 38))
        .chain(tv.ColorItem.init("Label selected", 39))
        .chain(tv.ColorItem.init("Label shortcut", 40));

    const dlg_items2 = tv.ColorItem.init("Button normal", 41)
        .chain(tv.ColorItem.init("Button default", 42))
        .chain(tv.ColorItem.init("Button selected", 43))
        .chain(tv.ColorItem.init("Button disabled", 44))
        .chain(tv.ColorItem.init("Button shortcut", 45))
        .chain(tv.ColorItem.init("Button shadow", 46))
        .chain(tv.ColorItem.init("Cluster normal", 47))
        .chain(tv.ColorItem.init("Cluster selected", 48))
        .chain(tv.ColorItem.init("Cluster shortcut", 49));

    const dlg_items3 = tv.ColorItem.init("Input normal", 50)
        .chain(tv.ColorItem.init("Input selected", 51))
        .chain(tv.ColorItem.init("Input arrow", 52))
        .chain(tv.ColorItem.init("History button", 53))
        .chain(tv.ColorItem.init("History sides", 54))
        .chain(tv.ColorItem.init("History bar page", 55))
        .chain(tv.ColorItem.init("History bar icons", 56))
        .chain(tv.ColorItem.init("List normal", 57))
        .chain(tv.ColorItem.init("List focused", 58))
        .chain(tv.ColorItem.init("List selected", 59))
        .chain(tv.ColorItem.init("List divider", 60))
        .chain(tv.ColorItem.init("Information pane", 61));

    const g3 = tv.ColorGroup.init("Dialogs/Calc")
        .addItem(dlg_items1.chain(dlg_items2).chain(dlg_items3));

    // Group 3: Viewer (items 8-13)
    const g4 = tv.ColorGroup.init("Viewer")
        .addItem(
        tv.ColorItem.init("Frame passive", 8)
            .chain(tv.ColorItem.init("Frame active", 9))
            .chain(tv.ColorItem.init("Frame icons", 10))
            .chain(tv.ColorItem.init("Scroll bar page", 11))
            .chain(tv.ColorItem.init("Scroll bar icons", 12))
            .chain(tv.ColorItem.init("Text", 13)),
    );

    // Group 4: Puzzle (items 8-14)
    const g5 = tv.ColorGroup.init("Puzzle")
        .addItem(
        tv.ColorItem.init("Frame passive", 8)
            .chain(tv.ColorItem.init("Frame active", 9))
            .chain(tv.ColorItem.init("Frame icons", 10))
            .chain(tv.ColorItem.init("Scroll bar page", 11))
            .chain(tv.ColorItem.init("Scroll bar icons", 12))
            .chain(tv.ColorItem.init("Normal text", 13))
            .chain(tv.ColorItem.init("Highlighted text", 14)),
    );

    // Group 5: Calendar (items 16-22)
    const g6 = tv.ColorGroup.init("Calendar")
        .addItem(
        tv.ColorItem.init("Frame passive", 16)
            .chain(tv.ColorItem.init("Frame active", 17))
            .chain(tv.ColorItem.init("Frame icons", 18))
            .chain(tv.ColorItem.init("Scroll bar page", 19))
            .chain(tv.ColorItem.init("Scroll bar icons", 20))
            .chain(tv.ColorItem.init("Normal text", 21))
            .chain(tv.ColorItem.init("Current day", 22)),
    );

    // Group 6: Ascii table (items 24-29)
    const g7 = tv.ColorGroup.init("Ascii table")
        .addItem(
        tv.ColorItem.init("Frame passive", 24)
            .chain(tv.ColorItem.init("Frame active", 25))
            .chain(tv.ColorItem.init("Frame icons", 26))
            .chain(tv.ColorItem.init("Scroll bar page", 27))
            .chain(tv.ColorItem.init("Scroll bar icons", 28))
            .chain(tv.ColorItem.init("Text", 29)),
    );

    const groups = g1.chain(g2).chain(g3).chain(g4).chain(g5).chain(g6).chain(g7);
    if (tv.ColorDialog.init(groups)) |dlg| {
        tv.viewSetOptions(dlg.ptr, tv.ofCentered);
        dlg.setDataFromApp();
        _ = tv.desktop().execView(dlg.asView());
        dlg.destroy();
    }
}

// ---------------------------------------------------------------------------
// Mouse dialog (matching C++ TMouseDialog)
// ---------------------------------------------------------------------------

fn mouse() void {
    const d = tv.Dialog.init(tv.Rect.init(0, 0, 34, 12), "Mouse options");
    tv.viewSetOptions(d.ptr, tv.ofCentered);

    // Scroll bar for double-click speed at TRect(3, 4, 30, 5)
    const scrollbar = tv.ScrollBar.init(tv.Rect.init(3, 4, 30, 5));
    tv.scrollBarSetParams(scrollbar.asAnyopaque(), 1, 1, 20, 20, 1);
    tv.scrollBarSetValue(scrollbar.asAnyopaque(), 8); // default double-click delay
    tv.viewSetOptions(scrollbar.asAnyopaque(), tv.ofSelectable);
    d.insert(scrollbar.asAnyopaque());

    // Label "~M~ouse double click" at TRect(2, 2, 21, 3)
    d.insert(tv.Label.init(tv.Rect.init(2, 2, 21, 3), "~M~ouse double click", scrollbar.asAnyopaque()));

    // Click tester text "Fast       Medium      Slow" at TRect(3, 3, 30, 4)
    d.insert(tv.StaticText.init(tv.Rect.init(3, 3, 30, 4), "Fast       Medium      Slow"));

    // Checkbox "~R~everse mouse buttons" at TRect(3, 6, 30, 7)
    const cb = tv.CheckBoxes.init(
        tv.Rect.init(3, 6, 30, 7),
        tv.SItem.init("~R~everse mouse buttons", null),
    );
    d.insert(cb);

    // OK button at TRect(9, 9, 19, 11)
    d.insert(tv.Button.init(tv.Rect.init(9, 9, 19, 11), "O~K~", tv.cmds.cmOK, tv.cmds.bfDefault));

    // Cancel button at TRect(21, 9, 31, 11)
    d.insert(tv.Button.init(tv.Rect.init(21, 9, 31, 11), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));

    _ = tv.appExecView(d.asView());
    d.destroy();
}

// ===========================================================================
//  Main entry point
// ===========================================================================

pub fn main() void {
    tv.editorSetDefaultDialog();
    var app = TVDemoApp.init();
    app.run();
    // Clear event viewer references before shutdown to prevent
    // getEvent from writing to destroyed terminal during cleanup
    g_event_viewer_win = null;
    g_event_viewer_terminal = null;
    app.deinit();
}
