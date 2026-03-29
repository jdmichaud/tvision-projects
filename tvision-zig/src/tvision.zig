// tvision - Idiomatic Zig wrapper for the tvision C++ TUI framework
//
// All public API is exposed through this module. Example code should
// never access the C shim directly (tv.c.*).

const c = @import("c.zig");

// ---- Core types ----
pub const Rect = @import("rect.zig").Rect;
pub const Point = @import("rect.zig").Point;
pub const Event = @import("event.zig").Event;
pub const DrawBuffer = @import("drawbuf.zig").DrawBuffer;

// ---- Constants ----
pub const keys = @import("keys.zig");
pub const cmds = @import("commands.zig");

// ---- Application ----
pub const Application = @import("app.zig").Application;
pub const DeskTop = @import("app.zig").DeskTop;
pub const desktop = @import("app.zig").desktop;
pub const appExecView = @import("app.zig").appExecView;
pub const appValidView = @import("app.zig").appValidView;
pub const appHandle = @import("app.zig").appHandle;

// ---- Subclassable views ----
pub const View = @import("view.zig").View;
pub const Window = @import("window.zig").Window;
pub const Scroller = @import("scrollbar.zig").Scroller;
pub const ScrollerCallbacks = @import("scrollbar.zig").ScrollerCallbacks;
pub const MenuBarBridge = @import("menu.zig").MenuBarBridge;

// ---- Menu building ----
pub const SubMenu = @import("menu.zig").SubMenu;
pub const MenuItem = @import("menu.zig").MenuItem;
pub const Menu = @import("menu.zig").Menu;
pub const StatusDef = @import("statusline.zig").StatusDef;

// ---- Dialogs and controls ----
pub const Dialog = @import("dialog.zig").Dialog;
pub const Button = @import("controls.zig").Button;
pub const StaticText = @import("controls.zig").StaticText;
pub const InputLine = @import("controls.zig").InputLine;
pub const Label = @import("controls.zig").Label;
pub const CheckBoxes = @import("controls.zig").CheckBoxes;
pub const RadioButtons = @import("controls.zig").RadioButtons;
pub const SItem = @import("controls.zig").SItem;
pub const ScrollBar = @import("scrollbar.zig").ScrollBar;

// ---- File dialogs ----
pub const FileDialog = @import("stddlg.zig").FileDialog;
pub const ChDirDialog = @import("stddlg.zig").ChDirDialog;

// ---- Color dialog ----
pub const ColorItem = @import("colorsel.zig").ColorItem;
pub const ColorGroup = @import("colorsel.zig").ColorGroup;
pub const ColorDialog = @import("colorsel.zig").ColorDialog;

// ---- Outline ----
pub const Node = @import("outline.zig").Node;
pub const Outline = @import("outline.zig").Outline;

// ---- File viewer ----
pub const FileWindow = @import("stddlg.zig").FileWindow;

// ---- Editor ----
pub const EditWindow = struct {
    pub fn init(bounds: Rect, filename: ?[*:0]const u8, number: i32) ?*anyopaque {
        return c.tv_edit_window_create(bounds.toC(), filename, number);
    }
};

// ---- Message box ----
pub const messageBox = @import("msgbox.zig").messageBox;

// ---- Option flags ----
pub const ofSelectable = c.TV_ofSelectable;
pub const ofCentered = c.TV_ofCentered;
pub const ofCenterX = c.TV_ofCenterX;
pub const ofCenterY = c.TV_ofCenterY;
pub const ofBuffered = c.TV_ofBuffered;
pub const ofFramed = c.TV_ofFramed;
pub const ofTileable = c.TV_ofTileable;
pub const ofFirstClick = c.TV_ofFirstClick;

// ---- Window flags ----
pub const wfMove = c.TV_wfMove;
pub const wfGrow = c.TV_wfGrow;
pub const wfClose = c.TV_wfClose;
pub const wfZoom = c.TV_wfZoom;
pub const wnNoNumber = c.TV_wnNoNumber;

// ---- Grow mode flags ----
pub const gfGrowLoX = c.TV_gfGrowLoX;
pub const gfGrowLoY = c.TV_gfGrowLoY;
pub const gfGrowHiX = c.TV_gfGrowHiX;
pub const gfGrowHiY = c.TV_gfGrowHiY;
pub const gfGrowAll = c.TV_gfGrowAll;

// ---- State flags ----
pub const sfVisible = c.TV_sfVisible;
pub const sfSelected = c.TV_sfSelected;
pub const sfExposed = c.TV_sfExposed;

// ---- MessageBox flags ----
pub const mfWarning = c.TV_mfWarning;
pub const mfError = c.TV_mfError;
pub const mfInformation = c.TV_mfInformation;
pub const mfConfirmation = c.TV_mfConfirmation;
pub const mfYesButton = c.TV_mfYesButton;
pub const mfNoButton = c.TV_mfNoButton;
pub const mfOKButton = c.TV_mfOKButton;
pub const mfCancelButton = c.TV_mfCancelButton;
pub const mfYesNoCancel = c.TV_mfYesNoCancel;
pub const mfOKCancel = c.TV_mfOKCancel;

// ---- Callback types (re-exported from C for bridge constructors) ----
pub const WindowCallbacks = c.TVWindowCallbacks;
pub const CPoint = c.TVPoint;

// ---- Window bridge (low-level: create a TWindow with C callbacks) ----

pub fn windowBridgeCreate(r: Rect, title: [*:0]const u8, number: i16, cbs: WindowCallbacks, zig_self: ?*anyopaque) ?*anyopaque {
    return c.tv_window_bridge_create(r.toC(), title, number, cbs, zig_self);
}

// ---- Helpers ----

pub fn rectGrow(r: Rect, dx: i32, dy: i32) Rect {
    return Rect.fromC(c.tv_rect_grow(r.toC(), dx, dy));
}

pub fn getMenuBar() ?*anyopaque {
    return c.tv_get_menubar();
}

pub fn message(receiver: *anyopaque, what: u16, command: u16, info: ?*anyopaque) ?*anyopaque {
    return c.tv_message(receiver, what, command, info);
}

pub fn objectDestroy(obj: *anyopaque) void {
    c.tv_object_destroy(obj);
}

pub fn viewEndModal(view: *anyopaque, command: u16) void {
    c.tv_view_end_modal(view, command);
}

pub fn appPutEvent(what: u16, command: u16) void {
    if (@import("app.zig").appHandle()) |app| {
        c.tv_app_put_event(app, what, command);
    }
}

// ---- Opaque handle operations (for any view/window/dialog pointer) ----

pub fn viewSetOptions(view: *anyopaque, opts: u16) void {
    c.tv_view_or_options(view, opts);
}

pub fn viewSetGrowMode(view: *anyopaque, mode: u16) void {
    c.tv_view_set_grow_mode(view, mode);
}

pub fn viewDrawView(view: *anyopaque) void {
    c.tv_view_draw_view(view);
}

pub fn viewGetSize(view: *anyopaque) Point {
    const p = c.tv_view_get_size(view);
    return .{ .x = p.x, .y = p.y };
}

pub fn viewGetColor(view: *anyopaque, index: u8) u32 {
    return c.tv_view_get_color(view, index);
}

pub fn viewWriteLine(view: *anyopaque, x: i16, y: i16, w: i16, h: i16, buf: DrawBuffer) void {
    c.tv_view_write_line(view, x, y, w, h, buf.handle);
}

pub fn viewSetCursor(view: *anyopaque, x: i32, y: i32) void {
    c.tv_view_set_cursor(view, x, y);
}

pub fn viewShowCursor(view: *anyopaque) void {
    c.tv_view_show_cursor(view);
}

pub fn viewSetEventMask(view: *anyopaque, mask: u16) void {
    c.tv_view_set_event_mask(view, mask);
}

pub fn viewGetState(view: *anyopaque, state: u16) bool {
    return c.tv_view_get_state(view, state) != 0;
}

pub fn windowSetTitle(win: *anyopaque, title: [*:0]const u8) void {
    c.tv_window_set_title(win, title);
}

pub fn windowGetExtent(win: *anyopaque) Rect {
    return Rect.fromC(c.tv_window_get_extent(win));
}

pub fn windowInsert(win: *anyopaque, view: *anyopaque) void {
    c.tv_window_insert(win, view);
}

pub fn windowSetFlags(win: *anyopaque, flags: u8) void {
    c.tv_window_set_flags(win, flags);
}

pub fn groupInsert(group: *anyopaque, view: *anyopaque) void {
    c.tv_group_insert(group, view);
}

// ---- App operations ----

pub fn appCascade() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_cascade(app);
}

pub fn appTile() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_tile(app);
}

pub fn appEnableCommand(cmd: u16) void {
    c.tv_app_enable_command(cmd);
}

pub fn appDisableCommand(cmd: u16) void {
    c.tv_app_disable_command(cmd);
}

pub fn screenGetMode() u16 {
    return c.tv_screen_get_mode();
}

pub fn appSetScreenMode(mode: u16) void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_set_screen_mode(app, mode);
}

pub fn editorSetDefaultDialog() void {
    c.tv_editor_set_default_dialog();
}

pub fn appSuspend() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_suspend(app);
}

pub fn appResume() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_resume(app);
}

/// Suspend the TUI, run a shell command, resume the TUI, and redraw.
/// Returns the exit code from system().
pub fn appShellExec(cmd: [*:0]const u8) i32 {
    if (@import("app.zig").appHandle()) |app| return c.tv_app_shell_exec(app, cmd);
    return -1;
}

pub fn scrollBarSetParams(sb: *anyopaque, value: i32, min: i32, max: i32, pgStep: i32, arStep: i32) void {
    c.tv_scrollbar_set_params(sb, value, min, max, pgStep, arStep);
}

pub fn scrollBarSetValue(sb: *anyopaque, value: i32) void {
    c.tv_scrollbar_set_value(sb, value);
}

pub fn appDosShell() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_dos_shell(app);
}

pub fn appRedraw() void {
    if (@import("app.zig").appHandle()) |app| c.tv_app_redraw(app);
}

// ---- Terminal ----

pub const Terminal = struct {
    ptr: *anyopaque,

    pub fn init(r: Rect, hsb: ?*anyopaque, vsb: ?*anyopaque, bufSize: u32) Terminal {
        return .{ .ptr = c.tv_terminal_create(r.toC(), hsb, vsb, bufSize).? };
    }

    pub fn write(self: Terminal, str: []const u8) void {
        _ = c.tv_terminal_write(self.ptr, str.ptr, @intCast(str.len));
    }

    pub fn asAnyopaque(self: Terminal) *anyopaque {
        return self.ptr;
    }
};

pub fn windowStandardScrollBar(win: *anyopaque, opts: u16) *anyopaque {
    return c.tv_window_standard_scrollbar(win, opts).?;
}

// ---- Editor introspection ----

pub fn editorIsEditWindow(view: *anyopaque) bool {
    return c.tv_editor_is_edit_window(view) != 0;
}

pub fn editorGetFilename(edit_window: *anyopaque) ?[*:0]const u8 {
    return c.tv_editor_get_filename(edit_window);
}

pub fn editorGetCursorPos(edit_window: *anyopaque) Point {
    var line: c_int = 0;
    var col: c_int = 0;
    c.tv_editor_get_cursor_pos(edit_window, &line, &col);
    return .{ .x = col, .y = line };
}

pub fn editorSetCursorLineCol(edit_window: *anyopaque, line: i32, col: i32) void {
    c.tv_editor_set_cursor_line_col(edit_window, line, col);
}

pub fn editorGetLineCount(edit_window: *anyopaque) i32 {
    return c.tv_editor_get_line_count(edit_window);
}

pub fn editorSetSelection(edit_window: *anyopaque, sel_start: u32, sel_end: u32) void {
    c.tv_editor_set_selection(edit_window, sel_start, sel_end);
}

pub fn editorLineStart(edit_window: *anyopaque, line: i32) u32 {
    return c.tv_editor_line_start(edit_window, line);
}

pub fn editorLineEnd(edit_window: *anyopaque, line: i32) u32 {
    return c.tv_editor_line_end(edit_window, line);
}

// ---- Desktop iteration ----

pub const ForEachFunc = *const fn (?*anyopaque, ?*anyopaque) callconv(.c) c_int;

pub fn desktopForEach(callback: ForEachFunc, arg: ?*anyopaque) void {
    if (c.tv_get_desktop()) |desk| {
        c.tv_desktop_for_each(desk, callback, arg);
    }
}

pub fn desktopFirstThat(pred: ForEachFunc, arg: ?*anyopaque) ?*anyopaque {
    if (c.tv_get_desktop()) |desk| {
        return c.tv_desktop_first_that(desk, pred, arg);
    }
    return null;
}

// ---- snprintf helper ----
pub fn snprintf(buf: []u8, fmt: [*:0]const u8, i: c_int, attr: c_int) void {
    _ = c.tv_snprintf(buf.ptr, @intCast(buf.len), fmt, i, attr);
}
