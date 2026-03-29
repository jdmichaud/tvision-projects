const std = @import("std");
const tv = @import("tvision");

const cmAbout: u16 = 100;
const cmPaletteView: u16 = 101;

// ---- TTestView ----

const cpTestView = [_]u8{ 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E };

const TestView = tv.View(struct {
    pub fn draw() void {
        // We need access to the view handle to call getColor/writeLine.
        // Use the global test_view_handle set during creation.
        const view = g_test_view orelse return;
        var buf = tv.DrawBuffer.init();
        defer buf.deinit();

        const size = tv.viewGetSize(view);
        var i: u8 = 1;
        while (i <= 6) : (i += 1) {
            const text_attr = tv.viewGetColor(view, i);
            var text: [128]u8 = undefined;
            tv.snprintf(&text, " This line uses index %02X, color is %02X ", @as(c_int, @intCast(i)), @as(c_int, @intCast(text_attr)));
            buf.moveStr(0, @ptrCast(&text), text_attr);
            tv.viewWriteLine(view, 0, @as(i16, @intCast(i - 1)), @intCast(size.x), 1, buf);
        }
        // Last line bypasses palettes
        buf.moveStr(0, "   This line bypasses the palettes!    ", 5);
        tv.viewWriteLine(view, 0, 6, @intCast(size.x), 7, buf);
    }

    pub fn getPalette() []const u8 {
        return &cpTestView;
    }
});

var g_test_view: ?*anyopaque = null;

// ---- TTestWindow ----

const TEST_WIDTH = 42;
const TEST_HEIGHT = 11;

const cpTestWindow = [_]u8{ 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D };
const cpBlueWindow = [_]u8{ 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
const cpCyanWindow = [_]u8{ 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17 };
const cpGrayWindow = [_]u8{ 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };

const blue_pal = cpBlueWindow ++ cpTestWindow;
const cyan_pal = cpCyanWindow ++ cpTestWindow;
const gray_pal = cpGrayWindow ++ cpTestWindow;

const TestWindow = tv.Window(struct {
    pub fn sizeLimits() struct { tv.Point, tv.Point } {
        return .{
            .{ .x = TEST_WIDTH, .y = TEST_HEIGHT },
            .{ .x = TEST_WIDTH, .y = TEST_HEIGHT },
        };
    }

    pub fn getPalette() []const u8 {
        // Default to blue window palette (palette member = 0)
        return &blue_pal;
    }
});

fn createTestWindow() *anyopaque {
    var win = TestWindow.init(tv.Rect.init(0, 0, TEST_WIDTH, TEST_HEIGHT), "", 0);
    const r = tv.rectGrow(win.getExtent(), -2, -2);
    var view = TestView.init(r);
    g_test_view = view.asAnyopaque();
    win.insert(view.asAnyopaque());
    win.orOptions(tv.ofCentered);
    win.setFlags(tv.wfMove | tv.wfClose);
    return win.asAnyopaque();
}

// ---- TTestApp ----

const cpTestAppC = [_]u8{ 0x3E, 0x2D, 0x72, 0x5F, 0x68, 0x4E };

// System palette (copied from tvision app.h cpAppColor)
const cpAppColor = [_]u8{
    0x71, 0x70, 0x78, 0x74, 0x20, 0x28, 0x24, 0x17, 0x1F, 0x1A, 0x31, 0x31, 0x1E, 0x71, 0x1F,
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x3E, 0x21, 0x3F, 0x70, 0x7F, 0x7A, 0x13, 0x13, 0x70, 0x7F, 0x7E,
    0x70, 0x7F, 0x7A, 0x13, 0x13, 0x70, 0x70, 0x7F, 0x7E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x70, 0x30,
    0x3F, 0x3E, 0x1F, 0x2F, 0x1A, 0x20, 0x72, 0x31, 0x31, 0x30, 0x2F, 0x3E, 0x31, 0x13, 0x38, 0x00,
    0x17, 0x1F, 0x1A, 0x71, 0x71, 0x1E, 0x17, 0x1F, 0x1E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x10, 0x30,
    0x3F, 0x3E, 0x70, 0x2F, 0x7A, 0x20, 0x12, 0x31, 0x31, 0x30, 0x2F, 0x3E, 0x31, 0x13, 0x38, 0x00,
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x3E, 0x30, 0x3F, 0x3E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x30, 0x70,
    0x7F, 0x7E, 0x1F, 0x2F, 0x1A, 0x20, 0x32, 0x31, 0x71, 0x70, 0x2F, 0x7E, 0x71, 0x13, 0x78, 0x00,
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x30, 0x3E, 0x1E,
};

const newColorPalette = cpAppColor ++ cpTestAppC;

const TestApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.what() == tv.cmds.evCommand) {
            switch (event.command()) {
                cmAbout => {
                    aboutDlg();
                    event.clear();
                },
                cmPaletteView => {
                    paletteView();
                    event.clear();
                },
                else => {},
            }
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        // Build menu items as a linked list (last to first)
        const exit_item = tv.MenuItem.init("E~x~it", tv.cmds.cmQuit, tv.keys.kbAltX);
        const pal_item = tv.MenuItem.initWithNext("~P~alette", cmPaletteView, tv.keys.kbAltP, exit_item.ptr);
        const about_item = tv.MenuItem.initWithNext("~A~bout...", cmAbout, tv.keys.kbAltA, pal_item.ptr);
        const menu = tv.Menu.init(about_item.ptr);
        return menu.menuBar(r.withHeight(1));
    }

    pub fn getPalette() []const u8 {
        return &newColorPalette;
    }
});

fn aboutDlg() void {
    const dlg = tv.Dialog.init(tv.Rect.init(0, 0, 47, 13), "About");
    dlg.insert(tv.StaticText.init(
        tv.Rect.init(2, 1, 45, 9),
        "\n\x03PALETTE EXAMPLE\n \n" ++
            "\x03A Turbo Vision Demo\n \n" ++
            "\x03written by\n \n" ++
            "\x03Borland C++ Tech Support\n",
    ));
    dlg.insert(tv.Button.init(tv.Rect.init(18, 10, 29, 12), "OK", tv.cmds.cmOK, tv.cmds.bfDefault));
    tv.viewSetOptions(dlg.ptr, tv.ofCentered);
    _ = tv.appExecView(dlg.asView());
    dlg.destroy();
}

fn paletteView() void {
    const view = createTestWindow();
    tv.desktop().insert(view);
}

pub fn main() void {
    var app = TestApp.init();
    app.run();
    app.deinit();
}
