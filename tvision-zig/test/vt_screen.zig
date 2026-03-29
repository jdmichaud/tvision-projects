// Minimal VT100 screen parser for tvision output comparison.
//
// Handles the subset of escape sequences that tvision produces:
// - Cursor positioning: CSI row;col H, CSI col G
// - SGR colors: CSI ...m
// - Character output (including UTF-8)
// - Erase: CSI J (erase display), CSI K (erase line)
// - Alternate screen: CSI ?1049h/l
// - Scroll regions, show/hide cursor, etc. (ignored but parsed)

const std = @import("std");

pub const Cell = struct {
    char: u21 = ' ',
    fg: u8 = 7, // default white
    bg: u8 = 0, // default black
    bold: bool = false,
};

pub const Screen = struct {
    cells: []Cell,
    cols: u16,
    rows: u16,
    cursor_row: u16 = 0,
    cursor_col: u16 = 0,
    cur_fg: u8 = 7,
    cur_bg: u8 = 0,
    cur_bold: bool = false,

    // Parser state
    state: enum { ground, escape, csi, osc } = .ground,
    params: [16]u16 = [_]u16{0} ** 16,
    param_count: u8 = 0,
    private_mode: bool = false,

    // UTF-8 decoding state
    utf8_buf: [4]u8 = undefined,
    utf8_len: u3 = 0,
    utf8_expected: u3 = 0,

    pub fn init(allocator: std.mem.Allocator, cols: u16, rows: u16) !Screen {
        const cells = try allocator.alloc(Cell, @as(usize, cols) * rows);
        for (cells) |*c| c.* = .{};
        return .{ .cells = cells, .cols = cols, .rows = rows };
    }

    pub fn deinit(self: *Screen, allocator: std.mem.Allocator) void {
        allocator.free(self.cells);
    }

    fn cellAt(self: *Screen, row: u16, col: u16) *Cell {
        if (row >= self.rows or col >= self.cols) return &self.cells[0]; // safety
        return &self.cells[@as(usize, row) * self.cols + col];
    }

    pub fn getText(self: *const Screen, row: u16, col: u16, len: u16) []const u8 {
        // Caller must provide a buffer. Use getTextBuf instead.
        _ = self;
        _ = row;
        _ = col;
        _ = len;
        return "";
    }

    pub fn getTextBuf(self: *const Screen, row: u16, col_start: u16, col_end: u16, buf: []u8) []const u8 {
        var pos: usize = 0;
        var col = col_start;
        while (col < col_end and col < self.cols and pos < buf.len - 4) : (col += 1) {
            const cell = self.cells[@as(usize, row) * self.cols + col];
            const cp = cell.char;
            if (cp < 128) {
                buf[pos] = @intCast(cp);
                pos += 1;
            } else {
                // UTF-8 encode
                var tmp: [4]u8 = undefined;
                const n = std.unicode.utf8Encode(cp, &tmp) catch 1;
                @memcpy(buf[pos .. pos + n], tmp[0..n]);
                pos += n;
            }
        }
        return buf[0..pos];
    }

    pub fn getRowText(self: *const Screen, row: u16, buf: []u8) []const u8 {
        return self.getTextBuf(row, 0, self.cols, buf);
    }

    pub fn feed(self: *Screen, data: []const u8) void {
        for (data) |byte| {
            self.feedByte(byte);
        }
    }

    fn feedByte(self: *Screen, byte: u8) void {
        switch (self.state) {
            .ground => {
                if (byte == 0x1b) {
                    self.state = .escape;
                } else if (byte == '\r') {
                    self.cursor_col = 0;
                } else if (byte == '\n') {
                    if (self.cursor_row < self.rows - 1) {
                        self.cursor_row += 1;
                    } else {
                        self.scrollUp();
                    }
                } else if (byte == '\t') {
                    self.cursor_col = @min(self.cursor_col + 8 - (self.cursor_col % 8), self.cols - 1);
                } else if (byte == 0x08) { // backspace
                    if (self.cursor_col > 0) self.cursor_col -= 1;
                } else if (byte >= 0x20) {
                    self.putChar(byte);
                }
            },
            .escape => {
                if (byte == '[') {
                    self.state = .csi;
                    self.param_count = 0;
                    self.params = [_]u16{0} ** 16;
                    self.private_mode = false;
                } else if (byte == ']') {
                    self.state = .osc;
                } else if (byte == '(' or byte == ')') {
                    // Charset designation - skip next byte
                    self.state = .ground;
                } else {
                    // Other ESC sequences - ignore
                    self.state = .ground;
                }
            },
            .csi => {
                if (byte == '?') {
                    self.private_mode = true;
                } else if (byte >= '0' and byte <= '9') {
                    if (self.param_count == 0) self.param_count = 1;
                    const idx = self.param_count - 1;
                    if (idx < 16) {
                        self.params[idx] = self.params[idx] * 10 + (byte - '0');
                    }
                } else if (byte == ';') {
                    if (self.param_count < 16) self.param_count += 1;
                } else if (byte == '>') {
                    // CSI > ... modifier - ignore
                } else {
                    // Dispatch CSI command
                    self.dispatchCSI(byte);
                    self.state = .ground;
                }
            },
            .osc => {
                // OSC sequences end with BEL (0x07) or ST (ESC \)
                if (byte == 0x07) {
                    self.state = .ground;
                } else if (byte == 0x1b) {
                    self.state = .escape; // might be ST (ESC \)
                }
                // Otherwise consume OSC data silently
            },
        }
    }

    fn dispatchCSI(self: *Screen, cmd: u8) void {
        const p0 = if (self.param_count >= 1) self.params[0] else 0;
        const p1 = if (self.param_count >= 2) self.params[1] else 0;

        switch (cmd) {
            'H', 'f' => {
                // CUP: Cursor Position - CSI row;col H
                const row = if (p0 > 0) p0 - 1 else 0;
                const col = if (p1 > 0) p1 - 1 else 0;
                self.cursor_row = @min(row, self.rows - 1);
                self.cursor_col = @min(col, self.cols - 1);
            },
            'G' => {
                // CHA: Cursor Horizontal Absolute - CSI col G
                const col = if (p0 > 0) p0 - 1 else 0;
                self.cursor_col = @min(col, self.cols - 1);
            },
            'A' => {
                // CUU: Cursor Up
                const n: u16 = if (p0 > 0) p0 else 1;
                self.cursor_row -|= n;
            },
            'B' => {
                // CUD: Cursor Down
                const n: u16 = if (p0 > 0) p0 else 1;
                self.cursor_row = @min(self.cursor_row + n, self.rows - 1);
            },
            'C' => {
                // CUF: Cursor Forward
                const n: u16 = if (p0 > 0) p0 else 1;
                self.cursor_col = @min(self.cursor_col + n, self.cols - 1);
            },
            'D' => {
                // CUB: Cursor Back
                const n: u16 = if (p0 > 0) p0 else 1;
                self.cursor_col -|= n;
            },
            'J' => {
                // ED: Erase in Display
                if (p0 == 0) {
                    // Erase below cursor
                    self.eraseRange(self.cursor_row, self.cursor_col, self.rows - 1, self.cols - 1);
                } else if (p0 == 1) {
                    // Erase above cursor
                    self.eraseRange(0, 0, self.cursor_row, self.cursor_col);
                } else if (p0 == 2) {
                    // Erase entire display
                    self.eraseRange(0, 0, self.rows - 1, self.cols - 1);
                }
            },
            'K' => {
                // EL: Erase in Line
                if (p0 == 0) {
                    self.eraseRange(self.cursor_row, self.cursor_col, self.cursor_row, self.cols - 1);
                } else if (p0 == 1) {
                    self.eraseRange(self.cursor_row, 0, self.cursor_row, self.cursor_col);
                } else if (p0 == 2) {
                    self.eraseRange(self.cursor_row, 0, self.cursor_row, self.cols - 1);
                }
            },
            'm' => {
                // SGR: Select Graphic Rendition
                self.processSGR();
            },
            'r' => {
                // DECSTBM: Set Scroll Region - ignore
            },
            'l', 'h' => {
                // SM/RM: Set/Reset Mode - ignore (handles cursor, alt screen, etc.)
            },
            's' => {}, // Save cursor - ignore
            'u' => {}, // Restore cursor - ignore
            'd' => {
                // VPA: Vertical Position Absolute
                const row = if (p0 > 0) p0 - 1 else 0;
                self.cursor_row = @min(row, self.rows - 1);
            },
            'S' => {
                // SU: Scroll Up
                const n = if (p0 > 0) p0 else 1;
                var i: u16 = 0;
                while (i < n) : (i += 1) self.scrollUp();
            },
            'T' => {
                // SD: Scroll Down - ignore for now
            },
            else => {}, // Unknown CSI - ignore
        }
    }

    fn processSGR(self: *Screen) void {
        if (self.param_count == 0) {
            // CSI m = reset
            self.cur_fg = 7;
            self.cur_bg = 0;
            self.cur_bold = false;
            return;
        }
        var i: u8 = 0;
        while (i < self.param_count) : (i += 1) {
            const p = self.params[i];
            switch (p) {
                0 => { self.cur_fg = 7; self.cur_bg = 0; self.cur_bold = false; },
                1 => { self.cur_bold = true; },
                22 => { self.cur_bold = false; },
                30...37 => { self.cur_fg = @intCast(p - 30); },
                38 => {
                    // Extended foreground: 38;5;n or 38;2;r;g;b
                    if (i + 1 < self.param_count and self.params[i + 1] == 5) {
                        if (i + 2 < self.param_count) {
                            self.cur_fg = @intCast(self.params[i + 2]);
                            i += 2;
                        }
                    }
                },
                39 => { self.cur_fg = 7; }, // default fg
                40...47 => { self.cur_bg = @intCast(p - 40); },
                48 => {
                    // Extended background: 48;5;n
                    if (i + 1 < self.param_count and self.params[i + 1] == 5) {
                        if (i + 2 < self.param_count) {
                            self.cur_bg = @intCast(self.params[i + 2]);
                            i += 2;
                        }
                    }
                },
                49 => { self.cur_bg = 0; }, // default bg
                90...97 => { self.cur_fg = @intCast(p - 90 + 8); }, // bright fg
                100...107 => { self.cur_bg = @intCast(p - 100 + 8); }, // bright bg
                else => {},
            }
        }
    }

    fn putChar(self: *Screen, byte: u8) void {
        // Handle UTF-8 multi-byte sequences
        if (self.utf8_expected > 0) {
            self.utf8_buf[self.utf8_len] = byte;
            self.utf8_len += 1;
            if (self.utf8_len < self.utf8_expected) return; // need more bytes
            // Decode complete sequence
            const cp = std.unicode.utf8Decode(self.utf8_buf[0..self.utf8_len]) catch '?';
            self.utf8_expected = 0;
            self.utf8_len = 0;
            self.putCodepoint(cp);
            return;
        }
        if (byte >= 0xC0) {
            // Start of multi-byte UTF-8
            self.utf8_buf[0] = byte;
            self.utf8_len = 1;
            self.utf8_expected = if (byte < 0xE0) 2 else if (byte < 0xF0) 3 else 4;
            return;
        }
        self.putCodepoint(byte);
    }

    fn putCodepoint(self: *Screen, cp: u21) void {
        if (self.cursor_col >= self.cols) {
            self.cursor_col = 0;
            if (self.cursor_row < self.rows - 1) {
                self.cursor_row += 1;
            } else {
                self.scrollUp();
            }
        }
        const cell = self.cellAt(self.cursor_row, self.cursor_col);
        cell.char = cp;
        cell.fg = self.cur_fg;
        cell.bg = self.cur_bg;
        cell.bold = self.cur_bold;
        self.cursor_col += 1;
    }

    fn eraseRange(self: *Screen, r1: u16, c1: u16, r2: u16, c2: u16) void {
        var row = r1;
        while (row <= r2 and row < self.rows) : (row += 1) {
            var col: u16 = if (row == r1) c1 else 0;
            const end_col: u16 = if (row == r2) c2 + 1 else self.cols;
            while (col < end_col and col < self.cols) : (col += 1) {
                const cell = self.cellAt(row, col);
                cell.* = .{ .fg = self.cur_fg, .bg = self.cur_bg };
            }
        }
    }

    fn scrollUp(self: *Screen) void {
        const line_len = @as(usize, self.cols);
        const total = @as(usize, self.cols) * self.rows;
        std.mem.copyForwards(Cell, self.cells[0 .. total - line_len], self.cells[line_len..total]);
        for (self.cells[total - line_len .. total]) |*c| c.* = .{};
    }

    // Compare two screens - returns true if text content matches
    pub fn textEquals(a: *const Screen, b: *const Screen) bool {
        if (a.cols != b.cols or a.rows != b.rows) return false;
        for (a.cells, b.cells) |ca, cb| {
            if (ca.char != cb.char) return false;
        }
        return true;
    }

    // Compare two screens including colors
    pub fn equals(a: *const Screen, b: *const Screen) bool {
        if (a.cols != b.cols or a.rows != b.rows) return false;
        for (a.cells, b.cells) |ca, cb| {
            if (ca.char != cb.char or ca.fg != cb.fg or ca.bg != cb.bg or ca.bold != cb.bold) return false;
        }
        return true;
    }

    // Find first difference between two screens
    pub fn firstDiff(a: *const Screen, b: *const Screen) ?struct { row: u16, col: u16, a_char: u21, b_char: u21 } {
        if (a.cols != b.cols or a.rows != b.rows) return .{ .row = 0, .col = 0, .a_char = 0, .b_char = 0 };
        for (a.cells, b.cells, 0..) |ca, cb, i| {
            if (ca.char != cb.char or ca.fg != cb.fg or ca.bg != cb.bg) {
                const row: u16 = @intCast(i / a.cols);
                const col: u16 = @intCast(i % a.cols);
                return .{ .row = row, .col = col, .a_char = ca.char, .b_char = cb.char };
            }
        }
        return null;
    }
};
