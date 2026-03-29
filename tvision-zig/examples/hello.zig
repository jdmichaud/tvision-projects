const tv = @import("tvision");

const GreetThemCmd: u16 = 100;

const HelloApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.isCommand(GreetThemCmd)) {
            greetingBox();
            event.clear();
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        return tv.SubMenu.init("~H~ello", tv.keys.kbAltH)
            .item("~G~reeting...", GreetThemCmd, tv.keys.kbAltG)
            .line()
            .itemWithHint("E~x~it", tv.cmds.cmQuit, tv.cmds.cmQuit, "Alt-X")
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~Alt-X~ Exit", tv.keys.kbAltX, tv.cmds.cmQuit)
            .item(null, tv.keys.kbF10, tv.cmds.cmMenu)
            .statusLine(r.bottomRow());
    }
});

fn greetingBox() void {
    const d = tv.Dialog.init(tv.Rect.init(25, 5, 55, 16), "Hello, World!");
    d.insert(tv.StaticText.init(tv.Rect.init(3, 5, 15, 6), "How are you?"));
    d.insert(tv.Button.init(tv.Rect.init(16, 2, 28, 4), "Terrific", tv.cmds.cmCancel, tv.cmds.bfNormal));
    d.insert(tv.Button.init(tv.Rect.init(16, 4, 28, 6), "Ok", tv.cmds.cmCancel, tv.cmds.bfNormal));
    d.insert(tv.Button.init(tv.Rect.init(16, 6, 28, 8), "Lousy", tv.cmds.cmCancel, tv.cmds.bfNormal));
    d.insert(tv.Button.init(tv.Rect.init(16, 8, 28, 10), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));
    _ = tv.desktop().execView(d.asView());
    d.destroy();
}

pub fn main() void {
    var app = HelloApp.init();
    app.run();
    app.deinit();
}
