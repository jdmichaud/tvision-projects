const std = @import("std");
const tv = @import("tvision");

const cmDirTree: u16 = 100;
const cmAbout: u16 = 101;

// ---- Directory scanning (files for the right pane) ----

const FileEntry = struct {
    name: [256]u8 = undefined,
    name_len: usize = 0,
    size: u64 = 0,
    mtime_sec: i64 = 0,
    mode: u32 = 0,
    readonly: bool = false,
};

var file_entries: [4096]FileEntry = undefined;
var file_count: usize = 0;

fn scanFiles(path: []const u8) void {
    file_count = 0;
    var dir = std.fs.cwd().openDir(path, .{ .iterate = true }) catch return;
    defer dir.close();
    var iter = dir.iterate();
    while (iter.next() catch null) |entry| {
        if (file_count >= file_entries.len) break;
        if (entry.kind == .directory) continue;
        var fe = &file_entries[file_count];
        const len = @min(entry.name.len, 255);
        @memcpy(fe.name[0..len], entry.name[0..len]);
        fe.name[len] = 0;
        fe.name_len = len;
        var path_buf: [512]u8 = undefined;
        const full = std.fmt.bufPrint(&path_buf, "{s}/{s}", .{ path, entry.name }) catch path;
        path_buf[@min(full.len, 511)] = 0;
        const stat = std.fs.cwd().statFile(full) catch {
            fe.size = 0;
            fe.mtime_sec = 0;
            fe.mode = 0;
            fe.readonly = false;
            file_count += 1;
            continue;
        };
        fe.size = stat.size;
        fe.mtime_sec = @intCast(@divTrunc(stat.mtime, std.time.ns_per_s));
        fe.mode = @intCast(stat.mode);
        fe.readonly = (stat.mode & 0o200) == 0; // no owner write = readonly
        file_count += 1;
    }
}

// ---- Build directory tree as TNode for TOutline ----

fn buildDirTree(path: []const u8) ?*anyopaque {
    var dir = std.fs.cwd().openDir(path, .{ .iterate = true }) catch return null;
    defer dir.close();
    var iter = dir.iterate();
    var dir_names: [512][256]u8 = undefined;
    var dir_count: usize = 0;
    while (iter.next() catch null) |entry| {
        if (entry.kind != .directory) continue;
        if (entry.name[0] == '.') continue;
        if (dir_count >= 512) break;
        const len = @min(entry.name.len, 255);
        @memcpy(dir_names[dir_count][0..len], entry.name[0..len]);
        dir_names[dir_count][len] = 0;
        dir_count += 1;
    }
    var dir_list: ?*anyopaque = null;
    var i = dir_count;
    while (i > 0) {
        i -= 1;
        var sub_path_buf: [512]u8 = undefined;
        const sub_path = std.fmt.bufPrint(&sub_path_buf, "{s}/{s}", .{
            path, @as([*:0]const u8, @ptrCast(&dir_names[i])),
        }) catch continue;
        sub_path_buf[@min(sub_path.len, 511)] = 0;
        // One level deep only
        const children = buildDirTreeShallow(sub_path);
        dir_list = tv.Node.init(@ptrCast(&dir_names[i]), children, dir_list, false);
    }
    return dir_list;
}

fn buildDirTreeShallow(path: []const u8) ?*anyopaque {
    var dir = std.fs.cwd().openDir(path, .{ .iterate = true }) catch return null;
    defer dir.close();
    var iter = dir.iterate();
    var dir_names: [256][256]u8 = undefined;
    var dir_count: usize = 0;
    while (iter.next() catch null) |entry| {
        if (entry.kind != .directory) continue;
        if (entry.name[0] == '.') continue;
        if (dir_count >= 256) break;
        const len = @min(entry.name.len, 255);
        @memcpy(dir_names[dir_count][0..len], entry.name[0..len]);
        dir_names[dir_count][len] = 0;
        dir_count += 1;
    }
    var dir_list: ?*anyopaque = null;
    var i = dir_count;
    while (i > 0) {
        i -= 1;
        dir_list = tv.Node.init(@ptrCast(&dir_names[i]), null, dir_list, false);
    }
    return dir_list;
}

// ---- Right pane: file list (TScroller) ----

var file_pane_scroller: ?tv.Scroller = null;

fn filePaneDraw(_: ?*anyopaque) callconv(.c) void {
    const scroller = file_pane_scroller orelse return;
    const view = scroller.ptr;
    var buf = tv.DrawBuffer.init();
    defer buf.deinit();
    const size = tv.viewGetSize(view);
    const delta = scroller.getDelta();
    const attr = tv.viewGetColor(view, 1);

    var y: i16 = 0;
    while (y < @as(i16, @intCast(size.y))) : (y += 1) {
        buf.moveChar(0, ' ', attr, @intCast(size.x));
        const idx: usize = @intCast(@max(0, @as(i32, y) + delta.y));
        if (file_count == 0 and y == 0) {
            buf.moveStr(2, "<no files>", attr);
        } else if (idx < file_count) {
            const fe = &file_entries[idx];
            // Format: name (18 chars)  size (8)  mm-dd-yy  hh:mm  arsh
            const epoch = std.time.epoch.EpochSeconds{ .secs = @intCast(@max(0, fe.mtime_sec)) };
            const day_info = epoch.getEpochDay();
            const year_day = day_info.calculateYearDay();
            const month_day = year_day.calculateMonthDay();
            const day_sec = epoch.getDaySeconds();
            const year_short = year_day.year % 100;
            const month: u8 = @intFromEnum(month_day.month);
            const mday: u8 = month_day.day_index + 1;
            const hour = day_sec.getHoursIntoDay();
            const minute = day_sec.getMinutesIntoHour();
            const r_ch: u8 = if (fe.readonly) 'r' else '-';
            var line: [128]u8 = undefined;
            const name_slice: []const u8 = fe.name[0..fe.name_len];
            const formatted = std.fmt.bufPrint(&line, "{s:<18}  {d:>8} {d:>2}-{d:0>2}-{d:0>2}  {d:>2}:{d:0>2}  a{c}--", .{
                name_slice, fe.size,
                month, mday, year_short,
                hour, minute,
                r_ch,
            }) catch "???";
            line[@min(formatted.len, 127)] = 0;
            buf.moveStr(0, @ptrCast(&line), attr);
        }
        tv.viewWriteLine(view, 0, y, @intCast(size.x), 1, buf);
    }
}

fn filePaneHandleEvent(_: ?*anyopaque, _: ?*anyopaque) callconv(.c) void {
    // Bridge calls TScroller::handleEvent automatically.
}

fn updateFilePane() void {
    if (file_pane_scroller) |scroller| {
        if (file_count == 0) {
            scroller.setLimit(1, 1);
        } else {
            scroller.setLimit(50, @intCast(file_count));
        }
        tv.viewDrawView(scroller.ptr);
    }
}

// ---- Left pane: outline focused callback ----

var outline_obj: ?tv.Outline = null;
var dir_window_handle: ?*anyopaque = null;
var outline_ready: bool = false;

fn outlineFocused(_: ?*anyopaque, _: c_int) callconv(.c) void {
    // Don't process during construction
    if (!outline_ready) return;
    const ol = outline_obj orelse return;
    var path_buf: [256]u8 = undefined;
    const path_slice = ol.getCurrentPath(&path_buf);
    scanFiles(path_slice);
    updateFilePane();
    if (dir_window_handle) |win| {
        // path_buf is already null-terminated by getCurrentPath
        tv.windowSetTitle(win, @ptrCast(&path_buf));
    }
}

// ---- Dir window ----

fn createDirWindow(drive: [*:0]const u8) ?*anyopaque {
    const drive_slice = std.mem.span(drive);
    outline_ready = false;

    // Window: TRect(1,1,76,21) matching C++ original
    const cbs = tv.WindowCallbacks{
        .handleEvent = null,
        .sizeLimits = &dirWindowSizeLimits,
        .getPalette = null,
    };
    const win = tv.windowBridgeCreate(
        tv.Rect.init(1, 1, 76, 21), drive, 0, cbs, null,
    ) orelse return null;
    dir_window_handle = win;

    // -- Right pane scrollbars (matching C++ coordinates) --
    const fp_vsb = tv.ScrollBar.init(tv.Rect.init(74, 1, 75, 15));
    const fp_hsb = tv.ScrollBar.init(tv.Rect.init(22, 15, 73, 16));

    // -- Right pane: file list TRect(21,1,74,15) with ofFramed --
    const fp_cbs = tv.ScrollerCallbacks{
        .draw = &filePaneDraw,
        .handleEvent = &filePaneHandleEvent,
        .scrollDraw = null,
        .changeBounds = null,
    };
    const scroller = tv.Scroller.init(
        tv.Rect.init(21, 1, 74, 15), fp_hsb.asAnyopaque(), fp_vsb.asAnyopaque(), fp_cbs, null,
    ) orelse return null;
    file_pane_scroller = scroller;
    tv.viewSetOptions(scroller.ptr, tv.ofFramed);
    tv.viewSetGrowMode(scroller.ptr, tv.gfGrowHiY | tv.gfGrowHiX);

    tv.windowInsert(win, fp_hsb.asAnyopaque());
    tv.windowInsert(win, fp_vsb.asAnyopaque());
    tv.windowInsert(win, scroller.ptr);

    // -- Left pane scrollbars --
    const ol_vsb = tv.ScrollBar.init(tv.Rect.init(20, 1, 21, 19));
    const ol_hsb = tv.ScrollBar.init(tv.Rect.init(2, 19, 19, 20));

    // Build directory tree
    const dir_tree = tv.Node.init(drive, buildDirTree(drive_slice), null, true);

    // -- Left pane: outline TRect(1,1,20,19) with ofFramed --
    const ol = tv.Outline.init(
        tv.Rect.init(1, 1, 20, 19), ol_hsb.asAnyopaque(), ol_vsb.asAnyopaque(), dir_tree,
        &outlineFocused, null,
    );
    outline_obj = ol;
    if (ol) |o| {
        tv.viewSetOptions(o.asAnyopaque(), tv.ofFramed);
        tv.viewSetGrowMode(o.asAnyopaque(), tv.gfGrowHiY);
    }
    tv.viewSetGrowMode(ol_vsb.asAnyopaque(), tv.gfGrowHiY);
    tv.viewSetGrowMode(ol_hsb.asAnyopaque(), tv.gfGrowHiY | tv.gfGrowLoY);

    tv.windowInsert(win, ol_hsb.asAnyopaque());
    tv.windowInsert(win, ol_vsb.asAnyopaque());
    if (ol) |o| tv.windowInsert(win, o.asAnyopaque());

    // Initial file listing for root path
    scanFiles(drive_slice);
    updateFilePane();

    // Now allow focused callback to work
    outline_ready = true;

    return win;
}

fn dirWindowSizeLimits(_: ?*anyopaque, minP: ?*tv.CPoint, maxP: ?*tv.CPoint) callconv(.c) void {
    if (minP) |p| {
        p.x = 40;
        p.y = 10;
    }
    if (maxP) |p| {
        p.x = 120;
        p.y = 50;
    }
}

// ---- Application ----

var g_drive: [256]u8 = undefined;

const DirApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.what() == tv.cmds.evCommand) {
            switch (event.command()) {
                cmAbout => {
                    aboutBox();
                    event.clear();
                },
                cmDirTree => {
                    const win = createDirWindow(@ptrCast(&g_drive));
                    if (win) |w| tv.desktop().insert(w);
                    event.clear();
                },
                else => {},
            }
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        return tv.SubMenu.init("~\xF0~", tv.keys.kbNoKey)
            .item("~A~bout...", cmAbout, tv.keys.kbAltA)
            .chain(tv.SubMenu.init("~F~ile", tv.keys.kbAltF)
                .item("~N~ew Window...", cmDirTree, tv.keys.kbAltN)
                .line()
                .itemWithHint("E~x~it", tv.cmds.cmQuit, tv.cmds.cmQuit, "Alt-X"))
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~Alt-X~ Exit", tv.keys.kbAltX, tv.cmds.cmQuit)
            .item(null, tv.keys.kbF10, tv.cmds.cmMenu)
            .statusLine(r.bottomRow());
    }
});

fn aboutBox() void {
    const d = tv.Dialog.init(tv.Rect.init(0, 0, 39, 11), "About");
    tv.viewSetOptions(d.ptr, tv.ofCentered);
    d.insert(tv.StaticText.init(
        tv.Rect.init(9, 2, 30, 7),
        "\x03Outline Viewer Demo\n\n\x03Copyright (c) 1994\n\n\x03Borland International",
    ));
    d.insert(tv.Button.init(tv.Rect.init(14, 8, 25, 10), " OK", tv.cmds.cmOK, tv.cmds.bfDefault));
    _ = tv.appExecView(d.asView());
    d.destroy();
}

pub fn main() void {
    const args = std.process.argsAlloc(std.heap.page_allocator) catch &[_][:0]const u8{};
    const drive: []const u8 = if (args.len >= 2) args[1] else ".";
    const len = @min(drive.len, 255);
    @memcpy(g_drive[0..len], drive[0..len]);
    g_drive[len] = 0;

    var app = DirApp.init();
    const win = createDirWindow(@ptrCast(&g_drive));
    if (win) |w| tv.desktop().insert(w);
    app.run();
    app.deinit();
}
