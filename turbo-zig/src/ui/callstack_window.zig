const std = @import("std");
const tv = @import("tvision");
const gdbmi = @import("gdbmi");

pub const max_frames = gdbmi.max_stack_frames;

var frame_data: [max_frames]gdbmi.StackFrameInfo = undefined;
var frame_count: u32 = 0;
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
    const width: i32 = 45;
    const bounds = tv.Rect.init(desk_size.x - width, 1, desk_size.x, desk_size.y - 1);

    const cbs = tv.WindowCallbacks{
        .handleEvent = null,
        .sizeLimits = null,
        .getPalette = null,
    };
    const win = tv.windowBridgeCreate(bounds, "Call Stack", tv.wnNoNumber, cbs, null) orelse return;
    window_handle = win;

    const inner = tv.windowGetExtent(win);
    const vsb = tv.ScrollBar.init(tv.Rect.init(inner.b.x - inner.a.x - 1, 1, inner.b.x - inner.a.x, inner.b.y - inner.a.y - 1));

    const scroller_cbs = tv.ScrollerCallbacks{
        .draw = &callstackDraw,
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

    tv.windowInsert(win, vsb.asAnyopaque());
    tv.windowInsert(win, scroller.ptr);
    tv.viewSetGrowMode(win, tv.gfGrowLoX | tv.gfGrowHiX | tv.gfGrowHiY);

    desk.insert(win);
}

pub fn destroy() void {
    if (window_handle) |win| {
        tv.objectDestroy(win);
        window_handle = null;
        scroller_handle = null;
    }
}

pub fn updateFrames(frames: *const [max_frames]gdbmi.StackFrameInfo, count: u32) void {
    frame_count = @min(count, max_frames);
    for (0..frame_count) |i| {
        frame_data[i] = frames[i];
    }

    if (scroller_handle) |s| {
        const scroller = tv.Scroller{ .ptr = s };
        scroller.setLimit(80, @intCast(frame_count));
        tv.viewDrawView(s);
    }
}

fn callstackDraw(zig_self: ?*anyopaque) callconv(.c) void {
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

        if (idx < frame_count) {
            const frame = &frame_data[idx];
            // Format: "#N func (file:line)"
            var line_buf: [80]u8 = undefined;
            const text = std.fmt.bufPrint(&line_buf, "#{d} {s} ({s}:{d})", .{
                frame.level, frame.func, frame.file, frame.line,
            }) catch "";
            line_buf[@min(text.len, 79)] = 0;
            buf.moveStr(0, @ptrCast(&line_buf), color);
        }

        tv.viewWriteLine(s, 0, @intCast(row), @intCast(size.x), 1, buf);
    }
}
