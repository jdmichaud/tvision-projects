const tv = @import("tvision");

// ---- Custom command constants ----

const cmChangeDrct: u16 = 102;

// Editor-specific commands (from tvision editors.h)
const cmFind: u16 = 82;
const cmReplace: u16 = 83;
const cmSearchAgain: u16 = 84;

// Standard commands not in the Zig wrappers
const cmTile: u16 = 25;
const cmCascade: u16 = 26;

// Extra key codes not yet exposed in keys.zig
const kbCtrlN: u16 = 0x000e;
const kbCtrlQ: u16 = 0x0011;
const kbCtrlW: u16 = 0x0017;
const kbCtrlU: u16 = 0x0015;
const kbCtrlF5: u16 = 0x6200;
const kbShiftDel: u16 = 0x0700;
const kbCtrlIns: u16 = 0x0400;
const kbShiftIns: u16 = 0x0500;
const kbCtrlDel: u16 = 0x0600;
const kbShiftF6: u16 = 0x5900;
const kbAltF3: u16 = 0x6a00;

// ---- Editor window management ----

fn openEditor(filename: ?[*:0]const u8) void {
    const desk = tv.desktop();
    const size = tv.viewGetSize(desk.ptr);
    const bounds = tv.Rect.init(0, 0, size.x, size.y);
    const win = tv.EditWindow.init(bounds, filename, tv.wnNoNumber) orelse return;
    const valid = tv.appValidView(win) orelse return;
    desk.insert(valid);
}

fn fileOpen() void {
    const dlg = tv.FileDialog.init(
        "*.*",
        "Open file",
        "~N~ame",
        tv.FileDialog.fdOpenButton,
        100,
    ) orelse return;
    const result = tv.desktop().execView(dlg.asView());
    if (result != tv.cmds.cmCancel) {
        var buf: [256]u8 = undefined;
        const name = dlg.getFileName(&buf);
        if (name.len > 0) {
            buf[name.len] = 0;
            openEditor(@ptrCast(&buf));
        }
    }
    dlg.destroy();
}

fn fileNew() void {
    openEditor(null);
}

fn changeDir() void {
    const dlg = tv.ChDirDialog.init(0x0000, 0) orelse return;
    _ = tv.desktop().execView(dlg.asView());
    dlg.destroy();
}

// ---- Application ----

const EditorApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.what() != tv.cmds.evCommand) return;

        switch (event.command()) {
            tv.cmds.cmOpen => {
                fileOpen();
                event.clear();
            },
            tv.cmds.cmNew => {
                fileNew();
                event.clear();
            },
            cmChangeDrct => {
                changeDir();
                event.clear();
            },
            cmTile => {
                tv.appTile();
                event.clear();
            },
            cmCascade => {
                tv.appCascade();
                event.clear();
            },
            else => {},
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        const file = tv.SubMenu.init("~F~ile", tv.keys.kbAltF)
            .itemWithHint("~O~pen", tv.cmds.cmOpen, tv.keys.kbF3, "F3")
            .itemWithHint("~N~ew", tv.cmds.cmNew, kbCtrlN, "Ctrl-N")
            .itemWithHint("~S~ave", tv.cmds.cmSave, tv.keys.kbF2, "F2")
            .item("S~a~ve as...", tv.cmds.cmSaveAs, tv.keys.kbNoKey)
            .line()
            .item("~C~hange dir...", cmChangeDrct, tv.keys.kbNoKey)
            .itemWithHint("E~x~it", tv.cmds.cmQuit, kbCtrlQ, "Ctrl-Q");

        const edit = tv.SubMenu.init("~E~dit", tv.keys.kbAltE)
            .itemWithHint("~U~ndo", tv.cmds.cmUndo, kbCtrlU, "Ctrl-U")
            .line()
            .itemWithHint("Cu~t~", tv.cmds.cmCut, kbShiftDel, "Shift-Del")
            .itemWithHint("~C~opy", tv.cmds.cmCopy, kbCtrlIns, "Ctrl-Ins")
            .itemWithHint("~P~aste", tv.cmds.cmPaste, kbShiftIns, "Shift-Ins")
            .line()
            .itemWithHint("~C~lear", tv.cmds.cmClear, kbCtrlDel, "Ctrl-Del");

        const search = tv.SubMenu.init("~S~earch", tv.keys.kbAltS)
            .item("~F~ind...", cmFind, tv.keys.kbNoKey)
            .item("~R~eplace...", cmReplace, tv.keys.kbNoKey)
            .item("~S~earch again", cmSearchAgain, tv.keys.kbNoKey);

        const windows = tv.SubMenu.init("~W~indows", tv.keys.kbAltW)
            .itemWithHint("~S~ize/move", tv.cmds.cmResize, kbCtrlF5, "Ctrl-F5")
            .itemWithHint("~Z~oom", tv.cmds.cmZoom, tv.keys.kbF5, "F5")
            .item("~T~ile", cmTile, tv.keys.kbNoKey)
            .item("C~a~scade", cmCascade, tv.keys.kbNoKey)
            .itemWithHint("~N~ext", tv.cmds.cmNext, tv.keys.kbF6, "F6")
            .itemWithHint("~P~revious", tv.cmds.cmPrev, kbShiftF6, "Shift-F6")
            .itemWithHint("~C~lose", tv.cmds.cmClose, kbCtrlW, "Ctrl+W");

        return file.chain(edit).chain(search).chain(windows)
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item(null, tv.keys.kbAltX, tv.cmds.cmQuit)
            .item("~F2~ Save", tv.keys.kbF2, tv.cmds.cmSave)
            .item("~F3~ Open", tv.keys.kbF3, tv.cmds.cmOpen)
            .item("~Ctrl-W~ Close", kbAltF3, tv.cmds.cmClose)
            .item("~F5~ Zoom", tv.keys.kbF5, tv.cmds.cmZoom)
            .item("~F6~ Next", tv.keys.kbF6, tv.cmds.cmNext)
            .item("~F10~ Menu", tv.keys.kbF10, tv.cmds.cmMenu)
            .item(null, kbShiftDel, tv.cmds.cmCut)
            .item(null, kbCtrlIns, tv.cmds.cmCopy)
            .item(null, kbShiftIns, tv.cmds.cmPaste)
            .item(null, kbCtrlF5, tv.cmds.cmResize)
            .statusLine(r.bottomRow());
    }
});

pub fn main() void {
    var app = EditorApp.init();

    // Disable editor commands that require an active editor window.
    // TEditWindow enables these when it receives focus.
    tv.appDisableCommand(tv.cmds.cmSave);
    tv.appDisableCommand(tv.cmds.cmSaveAs);
    tv.appDisableCommand(tv.cmds.cmCut);
    tv.appDisableCommand(tv.cmds.cmCopy);
    tv.appDisableCommand(tv.cmds.cmPaste);
    tv.appDisableCommand(tv.cmds.cmClear);
    tv.appDisableCommand(tv.cmds.cmUndo);
    tv.appDisableCommand(cmFind);
    tv.appDisableCommand(cmReplace);
    tv.appDisableCommand(cmSearchAgain);

    app.run();
    app.deinit();
}
