const c = @import("c.zig");

pub const Event = opaque {
    pub fn what(self: *Event) u16 {
        return c.tv_event_what(self);
    }

    pub fn command(self: *Event) u16 {
        return c.tv_event_command(self);
    }

    pub fn isCommand(self: *Event, cmd: u16) bool {
        return self.what() == c.TV_evCommand and self.command() == cmd;
    }

    pub fn infoInt(self: *Event) c_int {
        return c.tv_event_info_int(self);
    }

    pub fn clear(self: *Event) void {
        c.tv_event_clear(self);
    }
};
