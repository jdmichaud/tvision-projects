const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;

pub const StatusDef = struct {
    ptr: *anyopaque,

    pub fn init(min_val: u16, max_val: u16) StatusDef {
        return .{ .ptr = c.tv_status_def_create(min_val, max_val).? };
    }

    pub fn item(self: StatusDef, text: ?[*:0]const u8, key: u16, cmd: u16) StatusDef {
        const si = c.tv_status_item_create(text, key, cmd).?;
        return .{ .ptr = c.tv_status_def_add_item(self.ptr, si).? };
    }

    pub fn statusLine(self: StatusDef, r: Rect) *anyopaque {
        return c.tv_statusline_create(r.toC(), self.ptr).?;
    }
};
