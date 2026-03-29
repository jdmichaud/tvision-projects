const c = @import("c.zig");

pub const DrawBuffer = struct {
    handle: *anyopaque,

    pub fn init() DrawBuffer {
        return .{ .handle = c.tv_drawbuf_create().? };
    }

    pub fn deinit(self: DrawBuffer) void {
        c.tv_drawbuf_destroy(self.handle);
    }

    pub fn moveStr(self: DrawBuffer, indent: u16, str: [*:0]const u8, attr: u32) void {
        c.tv_drawbuf_move_str(self.handle, indent, str, attr);
    }

    pub fn moveChar(self: DrawBuffer, indent: u16, ch: u8, attr: u32, count: u16) void {
        c.tv_drawbuf_move_char(self.handle, indent, @intCast(ch), attr, count);
    }

    pub fn asAnyopaque(self: DrawBuffer) *anyopaque {
        return self.handle;
    }
};
