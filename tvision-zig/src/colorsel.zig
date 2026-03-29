const c = @import("c.zig");

pub const ColorItem = struct {
    ptr: *anyopaque,

    pub fn init(name: [*:0]const u8, index: u8) ColorItem {
        return .{ .ptr = c.tv_color_item_create(name, index).? };
    }

    pub fn chain(self: ColorItem, other: ColorItem) ColorItem {
        return .{ .ptr = c.tv_color_item_chain(self.ptr, other.ptr).? };
    }
};

pub const ColorGroup = struct {
    ptr: *anyopaque,

    pub fn init(name: [*:0]const u8) ColorGroup {
        return .{ .ptr = c.tv_color_group_create(name).? };
    }

    pub fn addItem(self: ColorGroup, item: ColorItem) ColorGroup {
        return .{ .ptr = c.tv_color_group_add_item(self.ptr, item.ptr).? };
    }

    pub fn chain(self: ColorGroup, other: ColorGroup) ColorGroup {
        return .{ .ptr = c.tv_color_group_chain(self.ptr, other.ptr).? };
    }
};

pub const ColorDialog = struct {
    ptr: *anyopaque,

    pub fn init(groups: ColorGroup) ?ColorDialog {
        const ptr = c.tv_color_dialog_create(null, groups.ptr) orelse return null;
        return .{ .ptr = ptr };
    }

    pub fn setDataFromApp(self: ColorDialog) void {
        const app = @import("app.zig").appHandle() orelse return;
        c.tv_color_dialog_set_data_from_app(self.ptr, app);
    }

    pub fn asView(self: ColorDialog) *anyopaque {
        return self.ptr;
    }

    pub fn destroy(self: ColorDialog) void {
        c.tv_object_destroy(self.ptr);
    }
};
