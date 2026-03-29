const c = @import("c.zig");

pub fn messageBox(msg: [*:0]const u8, flags: u16) u16 {
    return c.tv_message_box(msg, flags);
}
