const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;
const Point = @import("rect.zig").Point;
const Event = @import("event.zig").Event;

pub fn Window(comptime Impl: type) type {
    return struct {
        const Self = @This();
        handle: *anyopaque,

        pub fn init(r: Rect, title: [*:0]const u8, number: i16) Self {
            const cbs = c.TVWindowCallbacks{
                .handleEvent = if (@hasDecl(Impl, "handleEvent")) &trampoline_handleEvent else null,
                .sizeLimits = if (@hasDecl(Impl, "sizeLimits")) &trampoline_sizeLimits else null,
                .getPalette = if (@hasDecl(Impl, "getPalette")) &trampoline_getPalette else null,
            };
            return .{ .handle = c.tv_window_bridge_create(r.toC(), title, number, cbs, null).? };
        }

        pub fn asAnyopaque(self: Self) *anyopaque {
            return self.handle;
        }

        pub fn setFlags(self: Self, flags: u8) void {
            c.tv_window_set_flags(self.handle, flags);
        }

        pub fn getExtent(self: Self) Rect {
            return Rect.fromC(c.tv_window_get_extent(self.handle));
        }

        pub fn insert(self: Self, view: *anyopaque) void {
            c.tv_window_insert(self.handle, view);
        }

        pub fn orOptions(self: Self, opts: u16) void {
            c.tv_view_or_options(self.handle, opts);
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
