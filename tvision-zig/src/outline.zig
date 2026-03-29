const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;

pub const Node = struct {
    pub fn init(text: [*:0]const u8, children: ?*anyopaque, next: ?*anyopaque, expanded: bool) *anyopaque {
        return c.tv_node_create(text, children, next, if (expanded) 1 else 0).?;
    }
};

pub const Outline = struct {
    ptr: *anyopaque,

    pub const FocusedFn = *const fn (?*anyopaque, c_int) callconv(.c) void;

    pub fn init(r: Rect, hsb: *anyopaque, vsb: *anyopaque, root: *anyopaque, focused_cb: FocusedFn, zig_self: ?*anyopaque) ?Outline {
        const ptr = c.tv_outline_create(r.toC(), hsb, vsb, root, focused_cb, zig_self) orelse return null;
        return .{ .ptr = ptr };
    }

    pub fn getCurrentPath(self: Outline, buf: []u8) []const u8 {
        c.tv_outline_get_current_path(self.ptr, buf.ptr, @intCast(buf.len));
        // Find null terminator
        for (buf, 0..) |ch, i| {
            if (ch == 0) return buf[0..i];
        }
        return buf;
    }

    pub fn asAnyopaque(self: Outline) *anyopaque {
        return self.ptr;
    }
};
