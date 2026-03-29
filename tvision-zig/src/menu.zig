const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;

pub const SubMenu = struct {
    ptr: *anyopaque,

    pub fn init(name: [*:0]const u8, key: u16) SubMenu {
        return .{ .ptr = c.tv_submenu_create(name, key, c.TV_hcNoContext).? };
    }

    pub fn initWithHelp(name: [*:0]const u8, key: u16, help_ctx: u16) SubMenu {
        return .{ .ptr = c.tv_submenu_create(name, key, help_ctx).? };
    }

    pub fn item(self: SubMenu, name: [*:0]const u8, cmd: u16, key: u16) SubMenu {
        const mi = c.tv_menu_item_create(name, cmd, key, c.TV_hcNoContext, null).?;
        return .{ .ptr = c.tv_submenu_add_item(self.ptr, mi).? };
    }

    pub fn itemWithHint(self: SubMenu, name: [*:0]const u8, cmd: u16, key: u16, hint: [*:0]const u8) SubMenu {
        const mi = c.tv_menu_item_create(name, cmd, key, c.TV_hcNoContext, hint).?;
        return .{ .ptr = c.tv_submenu_add_item(self.ptr, mi).? };
    }

    pub fn line(self: SubMenu) SubMenu {
        return .{ .ptr = c.tv_submenu_add_line(self.ptr).? };
    }

    pub fn chain(self: SubMenu, other: SubMenu) SubMenu {
        return .{ .ptr = c.tv_submenu_chain(self.ptr, other.ptr).? };
    }

    pub fn menuBar(self: SubMenu, r: Rect) *anyopaque {
        return c.tv_menubar_create(r.toC(), self.ptr).?;
    }
};

pub const MenuItem = struct {
    ptr: *anyopaque,

    pub fn init(name: [*:0]const u8, cmd: u16, key: u16) MenuItem {
        return .{ .ptr = c.tv_menu_item_create(name, cmd, key, c.TV_hcNoContext, null).? };
    }

    pub fn initWithNext(name: [*:0]const u8, cmd: u16, key: u16, next: ?*anyopaque) MenuItem {
        return .{ .ptr = c.tv_menu_item_create_with_next(name, cmd, key, c.TV_hcNoContext, null, next).? };
    }

    pub fn initSubmenu(name: [*:0]const u8, key: u16, submenu: *anyopaque, next: ?*anyopaque) MenuItem {
        return .{ .ptr = c.tv_menu_item_submenu(name, key, submenu, c.TV_hcNoContext, next).? };
    }

    pub fn chain(self: MenuItem, other: MenuItem) MenuItem {
        return .{ .ptr = c.tv_menu_item_chain(self.ptr, other.ptr).? };
    }
};

pub const Menu = struct {
    ptr: *anyopaque,

    pub fn init(items: *anyopaque) Menu {
        return .{ .ptr = c.tv_menu_create(items).? };
    }

    pub fn menuBar(self: Menu, r: Rect) *anyopaque {
        return c.tv_menubar_create_from_menu(r.toC(), self.ptr).?;
    }
};

pub const MenuBarBridge = struct {
    pub const HandleEventFn = *const fn (?*anyopaque, ?*anyopaque) callconv(.c) void;

    pub fn init(r: Rect, menu: *anyopaque, handleEvent: HandleEventFn) *anyopaque {
        const cbs = c.TVMenuBarCallbacks{ .handleEvent = handleEvent };
        return c.tv_menubar_bridge_create(r.toC(), menu, cbs, null).?;
    }

    pub fn setMenu(mb: *anyopaque, menu: *anyopaque) void {
        c.tv_menubar_set_menu(mb, menu);
    }
};

