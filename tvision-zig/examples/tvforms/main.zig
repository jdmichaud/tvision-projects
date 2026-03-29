const tv = @import("tvision");

const cmAboutBox: u16 = 2000;
const cmFormDemo: u16 = 2001;

const FormsApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.what() == tv.cmds.evCommand) {
            switch (event.command()) {
                cmAboutBox => {
                    aboutDlg();
                    event.clear();
                },
                cmFormDemo => {
                    phoneForm();
                    event.clear();
                },
                else => {},
            }
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        return tv.SubMenu.init("~F~ile", tv.keys.kbAltF)
            .item("~O~pen form...", cmFormDemo, tv.keys.kbF3)
            .line()
            .itemWithHint("E~x~it", tv.cmds.cmQuit, tv.cmds.cmQuit, "Alt-X")
            .chain(tv.SubMenu.init("~W~indows", tv.keys.kbAltW)
                .item("~A~bout...", cmAboutBox, tv.keys.kbNoKey))
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~Alt-X~ Exit", tv.keys.kbAltX, tv.cmds.cmQuit)
            .item("~F3~ Open", tv.keys.kbF3, cmFormDemo)
            .item("~Alt-F3~ Close", tv.keys.kbNoKey, tv.cmds.cmClose)
            .statusLine(r.bottomRow());
    }
});

fn aboutDlg() void {
    const d = tv.Dialog.init(tv.Rect.init(0, 0, 40, 11), "About");
    tv.viewSetOptions(d.ptr, tv.ofCentered);
    d.insert(tv.StaticText.init(
        tv.Rect.init(2, 1, 38, 7),
        "\n\x03Forms Demo\n\n" ++
            "\x03A Turbo Vision Demo\n\n" ++
            "\x03Zig Port\n",
    ));
    d.insert(tv.Button.init(tv.Rect.init(14, 8, 26, 10), "OK", tv.cmds.cmOK, tv.cmds.bfDefault));
    _ = tv.appExecView(d.asView());
    d.destroy();
}

fn phoneForm() void {
    const d = tv.Dialog.init(tv.Rect.init(2, 1, 76, 20), "Phone Directory");

    // Name field
    const name_il = tv.InputLine.init(tv.Rect.init(16, 2, 50, 3), 25);
    d.insert(name_il);
    d.insert(tv.Label.init(tv.Rect.init(2, 2, 15, 3), "~N~ame:", name_il));

    // Company field
    const company_il = tv.InputLine.init(tv.Rect.init(16, 4, 50, 5), 23);
    d.insert(company_il);
    d.insert(tv.Label.init(tv.Rect.init(2, 4, 15, 5), "~C~ompany:", company_il));

    // Phone field
    const phone_il = tv.InputLine.init(tv.Rect.init(16, 6, 40, 7), 20);
    d.insert(phone_il);
    d.insert(tv.Label.init(tv.Rect.init(2, 6, 15, 7), "~P~hone:", phone_il));

    // Category checkboxes
    const cb = tv.CheckBoxes.init(
        tv.Rect.init(16, 8, 40, 12),
        tv.SItem.init("Business",
            tv.SItem.init("Personal",
                tv.SItem.init("Vendor",
                    tv.SItem.init("Customer", null)))),
    );
    d.insert(cb);
    d.insert(tv.Label.init(tv.Rect.init(2, 8, 15, 9), "Ca~t~egory:", cb));

    // Contact type radio buttons
    const rb = tv.RadioButtons.init(
        tv.Rect.init(50, 2, 72, 6),
        tv.SItem.init("Phone",
            tv.SItem.init("Email",
                tv.SItem.init("Fax",
                    tv.SItem.init("Mail", null)))),
    );
    d.insert(rb);
    d.insert(tv.Label.init(tv.Rect.init(50, 1, 72, 2), "~T~ype:", rb));

    // Buttons
    d.insert(tv.Button.init(tv.Rect.init(2, 14, 14, 16), "~S~ave", tv.cmds.cmOK, tv.cmds.bfDefault));
    d.insert(tv.Button.init(tv.Rect.init(16, 14, 28, 16), "~D~elete", tv.cmds.cmNo, tv.cmds.bfNormal));
    d.insert(tv.Button.init(tv.Rect.init(30, 14, 42, 16), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));

    tv.viewSetOptions(d.ptr, tv.ofCentered);
    const result = tv.appExecView(d.asView());
    _ = result;
    d.destroy();
}

pub fn main() void {
    var app = FormsApp.init();
    app.run();
    app.deinit();
}
