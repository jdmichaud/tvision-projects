const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;

pub const Dialog = struct {
    ptr: *anyopaque,

    pub fn init(r: Rect, title: [*:0]const u8) Dialog {
        return .{ .ptr = c.tv_dialog_create(r.toC(), title).? };
    }

    pub fn insert(self: Dialog, view: *anyopaque) void {
        c.tv_group_insert(self.ptr, view);
    }

    pub fn asView(self: Dialog) *anyopaque {
        return c.tv_dialog_as_view(self.ptr).?;
    }

    pub fn destroy(self: Dialog) void {
        c.tv_object_destroy(self.ptr);
    }
};
