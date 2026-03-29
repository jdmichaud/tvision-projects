const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;
const Point = @import("rect.zig").Point;

pub const ScrollBar = struct {
    ptr: *anyopaque,

    pub const sbHorizontal: u16 = c.TV_sbHorizontal;
    pub const sbVertical: u16 = c.TV_sbVertical;
    pub const sbHandleKeyboard: u16 = c.TV_sbHandleKeyboard;

    pub fn init(r: Rect) ScrollBar {
        return .{ .ptr = c.tv_scrollbar_create(r.toC()).? };
    }

    pub fn asAnyopaque(self: ScrollBar) *anyopaque {
        return self.ptr;
    }
};

pub const ScrollerCallbacks = extern struct {
    draw: ?*const fn (?*anyopaque) callconv(.c) void = null,
    handleEvent: ?*const fn (?*anyopaque, ?*anyopaque) callconv(.c) void = null,
    scrollDraw: ?*const fn (?*anyopaque) callconv(.c) void = null,
    changeBounds: ?*const fn (?*anyopaque, c.TVRect) callconv(.c) void = null,
};

pub const Scroller = struct {
    ptr: *anyopaque,

    pub fn init(r: Rect, hsb: ?*anyopaque, vsb: ?*anyopaque, cbs: ScrollerCallbacks, zig_self: ?*anyopaque) ?Scroller {
        // Cast our Zig-defined extern struct to the C-imported type (identical layout)
        const c_cbs: c.TVScrollerCallbacks = @bitCast(cbs);
        const ptr = c.tv_scroller_bridge_create(r.toC(), hsb, vsb, c_cbs, zig_self) orelse return null;
        return .{ .ptr = ptr };
    }

    pub fn setLimit(self: Scroller, x: i32, y: i32) void {
        c.tv_scroller_set_limit(self.ptr, x, y);
    }

    pub fn getDelta(self: Scroller) Point {
        const d = c.tv_scroller_get_delta(self.ptr);
        return .{ .x = d.x, .y = d.y };
    }

    pub fn asAnyopaque(self: Scroller) *anyopaque {
        return self.ptr;
    }
};
