const c = @import("c.zig");
const Rect = @import("rect.zig").Rect;
const Event = @import("event.zig").Event;

pub fn desktop() DeskTop {
    return .{ .ptr = c.tv_get_desktop().? };
}

pub const DeskTop = struct {
    ptr: *anyopaque,

    pub fn execView(self: DeskTop, view: *anyopaque) u16 {
        return c.tv_desktop_exec_view(self.ptr, view);
    }

    pub fn insert(self: DeskTop, view: *anyopaque) void {
        c.tv_desktop_insert(self.ptr, view);
    }
};

// Store the app handle globally for handleEventSuper and other calls
var g_app_handle: ?*anyopaque = null;

pub fn appHandle() ?*anyopaque {
    return g_app_handle;
}

pub fn appHandleEventSuper(event: *Event) void {
    if (g_app_handle) |handle| {
        c.tv_app_handle_event_super(handle, @ptrCast(event));
    }
}

pub fn appExecView(view: *anyopaque) u16 {
    if (g_app_handle) |handle| {
        return c.tv_app_exec_view(handle, view);
    }
    return 0;
}

pub fn appValidView(view: *anyopaque) ?*anyopaque {
    if (g_app_handle) |handle| {
        return c.tv_app_valid_view(handle, view);
    }
    return null;
}

pub fn Application(comptime Impl: type) type {
    return struct {
        const Self = @This();
        handle: *anyopaque,

        pub fn init() Self {
            const cbs = c.TVAppCallbacksEx{
                .handleEvent = if (@hasDecl(Impl, "handleEvent")) &trampoline_handleEvent else null,
                .initMenuBar = if (@hasDecl(Impl, "initMenuBar")) &trampoline_initMenuBar else null,
                .initStatusLine = if (@hasDecl(Impl, "initStatusLine")) &trampoline_initStatusLine else null,
                .initDeskTop = null,
                .idle = if (@hasDecl(Impl, "idle")) &trampoline_idle else null,
                .getEvent = if (@hasDecl(Impl, "getEvent")) &trampoline_getEvent else null,
                .getPalette = if (@hasDecl(Impl, "getPalette")) &trampoline_getPalette else null,
            };
            const handle = c.tv_app_create_ex(cbs, null).?;
            g_app_handle = handle;
            return .{ .handle = handle };
        }

        pub fn run(self: *Self) void {
            c.tv_app_run(self.handle);
        }

        pub fn deinit(self: *Self) void {
            c.tv_app_destroy(self.handle);
            g_app_handle = null;
        }

        fn trampoline_handleEvent(_: ?*anyopaque, event: ?*anyopaque) callconv(.c) void {
            Impl.handleEvent(@ptrCast(event));
        }

        fn trampoline_initMenuBar(r: c.TVRect) callconv(.c) ?*anyopaque {
            return Impl.initMenuBar(Rect.fromC(r));
        }

        fn trampoline_initStatusLine(r: c.TVRect) callconv(.c) ?*anyopaque {
            return Impl.initStatusLine(Rect.fromC(r));
        }

        fn trampoline_getEvent(_: ?*anyopaque, event: ?*anyopaque) callconv(.c) void {
            Impl.getEvent(@ptrCast(event));
        }

        fn trampoline_idle(_: ?*anyopaque) callconv(.c) void {
            Impl.idle();
        }

        fn trampoline_getPalette(_: ?*anyopaque, data: [*c][*c]const u8, len: [*c]c_ushort) callconv(.c) c_int {
            if (@hasDecl(Impl, "getPalette")) {
                const pal = Impl.getPalette();
                data[0] = pal.ptr;
                len[0] = @intCast(pal.len);
                return 1;
            }
            return 0;
        }
    };
}
