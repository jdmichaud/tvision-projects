const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;
const Point = @import("rect.zig").Point;
const Event = @import("event.zig").Event;

pub fn View(comptime Impl: type) type {
    return struct {
        const Self = @This();
        handle: *anyopaque,

        pub fn init(r: Rect) Self {
            const cbs = c.TVViewCallbacks{
                .draw = if (@hasDecl(Impl, "draw")) &trampoline_draw else null,
                .handleEvent = if (@hasDecl(Impl, "handleEvent")) &trampoline_handleEvent else null,
                .setState = null,
                .sizeLimits = if (@hasDecl(Impl, "sizeLimits")) &trampoline_sizeLimits else null,
                .getHelpCtx = null,
                .getPalette = if (@hasDecl(Impl, "getPalette")) &trampoline_getPalette else null,
            };
            return .{ .handle = c.tv_view_bridge_create(r.toC(), cbs, null).? };
        }

        pub fn asAnyopaque(self: Self) *anyopaque {
            return self.handle;
        }

        pub fn getColor(self: Self, index: u8) u32 {
            return c.tv_view_get_color(self.handle, index);
        }

        pub fn writeLine(self: Self, x: i16, y: i16, w: i16, h: i16, buf: *anyopaque) void {
            c.tv_view_write_line(self.handle, x, y, w, h, buf);
        }

        pub fn orOptions(self: Self, opts: u16) void {
            c.tv_view_or_options(self.handle, opts);
        }

        fn trampoline_draw(_: ?*anyopaque) callconv(.c) void {
            Impl.draw();
        }
        fn trampoline_handleEvent(_: ?*anyopaque, event: ?*anyopaque) callconv(.c) void {
            Impl.handleEvent(@ptrCast(event));
        }
        fn trampoline_sizeLimits(_: ?*anyopaque, minP: ?*c.TVPoint, maxP: ?*c.TVPoint) callconv(.c) void {
            const mn, const mx = Impl.sizeLimits();
            if (minP) |p| {
                p.x = mn.x;
                p.y = mn.y;
            }
            if (maxP) |p| {
                p.x = mx.x;
                p.y = mx.y;
            }
        }
        fn trampoline_getPalette(_: ?*anyopaque, data: [*c][*c]const u8, len: [*c]c_ushort) callconv(.c) c_int {
            const pal = Impl.getPalette();
            data[0] = pal.ptr;
            len[0] = @intCast(pal.len);
            return 1;
        }
    };
}
