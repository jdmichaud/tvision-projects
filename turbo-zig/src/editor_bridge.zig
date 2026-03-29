const std = @import("std");
const tv = @import("tvision");

pub const EditorInfo = struct {
    handle: *anyopaque,
    filename: []const u8,
    line: u32,
    col: u32,
};

/// Find the active (focused) editor window on the desktop.
/// Returns null if no editor window is focused.
pub fn findActiveEditor() ?EditorInfo {
    // Use desktopFirstThat to find a selected EditWindow
    const result = tv.desktopFirstThat(&isSelectedEditor, null) orelse return null;
    return editorInfo(result);
}

/// Find an open editor window for the given filename.
pub fn getEditorForFile(filename: []const u8) ?*anyopaque {
    // We need to pass the filename to the callback. Use a static buffer.
    var ctx = FindFileCtx{ .filename = filename, .result = null };
    tv.desktopForEach(&findFileCallback, @ptrCast(&ctx));
    return ctx.result;
}

const FindFileCtx = struct {
    filename: []const u8,
    result: ?*anyopaque,
};

fn findFileCallback(view: ?*anyopaque, arg: ?*anyopaque) callconv(.c) c_int {
    const v = view orelse return 0;
    const ctx: *FindFileCtx = @ptrCast(@alignCast(arg orelse return 0));
    if (!tv.editorIsEditWindow(v)) return 0;

    if (tv.editorGetFilename(v)) |fname| {
        const name = std.mem.span(fname);
        if (std.mem.endsWith(u8, name, ctx.filename) or std.mem.eql(u8, name, ctx.filename)) {
            ctx.result = v;
            return 1; // stop iteration
        }
    }
    return 0;
}

/// Open a file in an editor window and scroll to the given line.
/// If the file is already open, focuses it and scrolls.
pub fn openFileAtLine(filename: []const u8, line: u32) void {
    if (getEditorForFile(filename)) |editor| {
        // File already open — focus it and scroll
        tv.editorSetCursorLineCol(editor, @intCast(line), 1);
        // TODO: focus the window (select it)
    } else {
        // Open the file
        var buf: [256]u8 = undefined;
        const len = @min(filename.len, 255);
        @memcpy(buf[0..len], filename[0..len]);
        buf[len] = 0;

        const desk = tv.desktop();
        const size = tv.viewGetSize(desk.ptr);
        const bounds = tv.Rect.init(0, 0, size.x, size.y);
        const win = tv.EditWindow.init(bounds, @ptrCast(&buf), tv.wnNoNumber) orelse return;
        const valid = tv.appValidView(win) orelse return;
        desk.insert(valid);

        // Now scroll to line
        tv.editorSetCursorLineCol(win, @intCast(line), 1);
    }
}

fn isSelectedEditor(view: ?*anyopaque, _: ?*anyopaque) callconv(.c) c_int {
    const v = view orelse return 0;
    if (!tv.editorIsEditWindow(v)) return 0;
    if (tv.viewGetState(v, tv.sfSelected)) return 1;
    return 0;
}

fn editorInfo(handle: *anyopaque) ?EditorInfo {
    if (!tv.editorIsEditWindow(handle)) return null;
    const fname = tv.editorGetFilename(handle) orelse return null;
    const pos = tv.editorGetCursorPos(handle);
    return .{
        .handle = handle,
        .filename = std.mem.span(fname),
        .line = @intCast(pos.y),
        .col = @intCast(pos.x),
    };
}

// ---- Execution bar highlighting ----

/// The editor handle that currently has the execution bar.
var highlighted_editor: ?*anyopaque = null;
/// The line number (1-based) currently highlighted.
var highlighted_line: u32 = 0;

/// Highlight a line in an editor window as the execution bar.
/// Opens the file if not already open. Clears any previous highlight.
pub fn setExecutionBar(filename: []const u8, line: u32) void {
    // Clear previous highlight
    clearExecutionBar();

    // Open/find the file and scroll to line
    openFileAtLine(filename, line);

    // Find the editor for this file
    const editor = getEditorForFile(filename) orelse return;

    // Select the entire line to create the execution bar visual
    const line_0 = @as(i32, @intCast(line)) - 1; // convert to 0-based
    const start = tv.editorLineStart(editor, line_0);
    const end = tv.editorLineEnd(editor, line_0);
    tv.editorSetSelection(editor, start, end);
    highlighted_editor = editor;
    highlighted_line = line;
    tv.viewDrawView(editor);
}

/// Clear the execution bar highlight from whatever editor has it.
pub fn clearExecutionBar() void {
    if (highlighted_editor) |editor| {
        tv.editorSetSelection(editor, 0, 0); // empty selection
        tv.viewDrawView(editor);
        highlighted_editor = null;
        highlighted_line = 0;
    }
}

/// Returns true if the given editor currently has the execution bar.
pub fn hasExecutionBar(editor: *anyopaque) bool {
    return highlighted_editor == editor;
}

/// Returns the currently highlighted line (1-based), or 0 if none.
pub fn getExecutionBarLine() u32 {
    return highlighted_line;
}
