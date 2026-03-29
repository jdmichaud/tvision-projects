const std = @import("std");
const tv = @import("tvision");

pub const max_watches = 32;

const WatchEntry = struct {
    expression: [256]u8 = [_]u8{0} ** 256,
    expression_len: usize = 0,
    value: [256]u8 = [_]u8{0} ** 256,
    value_len: usize = 0,
    in_scope: bool = true,
};

var watch_data: [max_watches]WatchEntry = [_]WatchEntry{.{}} ** max_watches;
var watch_count: usize = 0;
var scroller_handle: ?*anyopaque = null;
var window_handle: ?*anyopaque = null;

pub fn isVisible() bool {
    return window_handle != null;
}

pub fn toggle() void {
    if (window_handle != null) {
        destroy();
    } else {
        create();
    }
}

pub fn create() void {
    if (window_handle != null) return;

    const desk = tv.desktop();
    const desk_size = tv.viewGetSize(desk.ptr);
    const height: i32 = 7;
    const bounds = tv.Rect.init(0, desk_size.y - height, desk_size.x, desk_size.y);

    // Create window via bridge
    const cbs = tv.WindowCallbacks{
        .handleEvent = null,
        .sizeLimits = null,
        .getPalette = null,
    };
    const win = tv.windowBridgeCreate(bounds, "Watches", tv.wnNoNumber, cbs, null) orelse return;
    window_handle = win;

    // Create vertical scrollbar
    const inner = tv.windowGetExtent(win);
    const vsb = tv.ScrollBar.init(tv.Rect.init(inner.b.x - inner.a.x - 1, 1, inner.b.x - inner.a.x, inner.b.y - inner.a.y - 1));

    // Create scroller
    const scroller_cbs = tv.ScrollerCallbacks{
        .draw = &watchDraw,
        .handleEvent = null,
        .scrollDraw = null,
        .changeBounds = null,
    };
    const scroller = tv.Scroller.init(
        tv.Rect.init(1, 1, inner.b.x - inner.a.x - 1, inner.b.y - inner.a.y - 1),
        null,
        vsb.asAnyopaque(),
        scroller_cbs,
        null,
    ) orelse return;
    scroller_handle = scroller.ptr;

    // Insert into window
    tv.windowInsert(win, vsb.asAnyopaque());
    tv.windowInsert(win, scroller.ptr);

    // Set grow mode so it stays at bottom
    tv.viewSetGrowMode(win, tv.gfGrowHiX | tv.gfGrowLoY | tv.gfGrowHiY);

    // Insert into desktop (non-modal)
    desk.insert(win);
}

pub fn destroy() void {
    if (window_handle) |win| {
        tv.objectDestroy(win);
        window_handle = null;
        scroller_handle = null;
    }
}

pub fn updateData(expressions: []const []const u8, values: []const []const u8, in_scope: []const bool) void {
    watch_count = @min(expressions.len, max_watches);
    for (0..watch_count) |i| {
        const elen = @min(expressions[i].len, 255);
        @memcpy(watch_data[i].expression[0..elen], expressions[i][0..elen]);
        watch_data[i].expression_len = elen;

        if (i < values.len) {
            const vlen = @min(values[i].len, 255);
            @memcpy(watch_data[i].value[0..vlen], values[i][0..vlen]);
            watch_data[i].value_len = vlen;
        }

        if (i < in_scope.len) {
            watch_data[i].in_scope = in_scope[i];
        }
    }

    // Update scroll limits and redraw
    if (scroller_handle) |s| {
        const scroller = tv.Scroller{ .ptr = s };
        scroller.setLimit(80, @intCast(watch_count));
        tv.viewDrawView(s);
    }
}

fn watchDraw(zig_self: ?*anyopaque) callconv(.c) void {
    _ = zig_self;
    const s = scroller_handle orelse return;
    const scroller = tv.Scroller{ .ptr = s };
    const delta = scroller.getDelta();
    const size = tv.viewGetSize(s);

    var buf = tv.DrawBuffer.init();
    const color = tv.viewGetColor(s, 1);

    var row: i32 = 0;
    while (row < size.y) : (row += 1) {
        const idx: usize = @intCast(delta.y + row);
        buf.moveChar(0, ' ', color, @intCast(size.x));

        if (idx < watch_count) {
            const entry = &watch_data[idx];
            const elen: u16 = @intCast(@min(entry.expression_len, 250));
            buf.moveStr(0, @ptrCast(&entry.expression), color);
            if (entry.in_scope) {
                buf.moveStr(elen, " = ", color);
                buf.moveStr(elen + 3, @ptrCast(&entry.value), color);
            } else {
                buf.moveStr(elen, " : <out of scope>", color);
            }
        }

        tv.viewWriteLine(s, 0, @intCast(row), @intCast(size.x), 1, buf);
    }
}
