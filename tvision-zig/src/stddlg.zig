const c = @import("c.zig");

pub const FileDialog = struct {
    ptr: *anyopaque,

    pub const fdOpenButton: u16 = 0x0001;
    pub const fdOKButton: u16 = 0x0002;
    pub const fdReplaceButton: u16 = 0x0004;

    pub fn init(wildcard: [*:0]const u8, title: [*:0]const u8, inputName: [*:0]const u8, flags: u16, histId: u16) ?FileDialog {
        const ptr = c.tv_file_dialog_create(wildcard, title, inputName, flags, histId) orelse return null;
        return .{ .ptr = ptr };
    }

    pub fn getFileName(self: FileDialog, buf: []u8) []const u8 {
        const len = c.tv_file_dialog_get_filename(self.ptr, buf.ptr, @intCast(buf.len));
        return buf[0..@intCast(len)];
    }

    pub fn asView(self: FileDialog) *anyopaque {
        return c.tv_dialog_as_view(self.ptr).?;
    }

    pub fn destroy(self: FileDialog) void {
        c.tv_object_destroy(self.ptr);
    }
};

pub const ChDirDialog = struct {
    ptr: *anyopaque,

    pub fn init(opts: u16, histId: u16) ?ChDirDialog {
        const ptr = c.tv_chdir_dialog_create(opts, histId) orelse return null;
        return .{ .ptr = ptr };
    }

    pub fn asView(self: ChDirDialog) *anyopaque {
        return self.ptr;
    }

    pub fn destroy(self: ChDirDialog) void {
        c.tv_object_destroy(self.ptr);
    }
};

pub const FileWindow = struct {
    pub fn init(filename: [*:0]const u8) ?*anyopaque {
        return c.tv_file_window_create(filename);
    }
};
