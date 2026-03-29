const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;

pub const Button = struct {
    pub fn init(r: Rect, title: [*:0]const u8, cmd: u16, flags: u16) *anyopaque {
        return c.tv_button_create(r.toC(), title, cmd, flags).?;
    }
};

pub const StaticText = struct {
    pub fn init(r: Rect, text: [*:0]const u8) *anyopaque {
        return c.tv_static_text_create(r.toC(), text).?;
    }

    pub fn setText(st: *anyopaque, text: [*:0]const u8) void {
        c.tv_static_text_set_text(st, text);
    }
};

pub const InputLine = struct {
    pub fn init(r: Rect, maxLen: i32) *anyopaque {
        return c.tv_input_line_create(r.toC(), maxLen).?;
    }

    pub fn getData(il: *anyopaque) [*:0]const u8 {
        return c.tv_input_line_get_data(il).?;
    }

    pub fn setData(il: *anyopaque, text: [*:0]const u8) void {
        c.tv_input_line_set_data(il, text);
    }
};

pub const Label = struct {
    pub fn init(r: Rect, text: [*:0]const u8, link: *anyopaque) *anyopaque {
        return c.tv_label_create(r.toC(), text, link).?;
    }
};

pub const SItem = struct {
    pub fn init(text: [*:0]const u8, next: ?*anyopaque) *anyopaque {
        return c.tv_sitem_create(text, next).?;
    }
};

pub const CheckBoxes = struct {
    pub fn init(r: Rect, items: *anyopaque) *anyopaque {
        return c.tv_checkboxes_create(r.toC(), items).?;
    }
};

pub const RadioButtons = struct {
    pub fn init(r: Rect, items: *anyopaque) *anyopaque {
        return c.tv_radiobuttons_create(r.toC(), items).?;
    }
};
