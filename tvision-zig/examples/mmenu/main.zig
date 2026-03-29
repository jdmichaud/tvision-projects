const tv = @import("tvision");

const cmOne: u16 = 100;
const cmTwo: u16 = 101;
const cmThree: u16 = 102;
const cmCycle: u16 = 110;
const cmNothing: u16 = 111;
const cmMMChangeMenu: u16 = tv.cmds.cmMMChangeMenu;

// Store TMenu pointers for multi-menu switching
var menus: [3]*anyopaque = undefined;
var num_menus: usize = 0;
var cur_menu: usize = 0;

fn buildMenus() void {
    // Menu 1: Next + Menu One + File
    const m1_file = tv.Menu.init(
        tv.MenuItem.init("~N~ew", cmNothing, tv.keys.kbAltN)
            .chain(tv.MenuItem.init("~O~pen", cmNothing, tv.keys.kbAltO))
            .chain(tv.MenuItem.init("~S~ave", cmNothing, tv.keys.kbAltS))
            .chain(tv.MenuItem.init("S~a~ve all", cmNothing, tv.keys.kbAltA))
            .ptr,
    );
    const m1_sub = tv.Menu.init(
        tv.MenuItem.init("~O~ne", cmOne, tv.keys.kbAltO)
            .chain(tv.MenuItem.init("~T~wo", cmTwo, tv.keys.kbAltT))
            .chain(tv.MenuItem.init("T~h~ree", cmThree, tv.keys.kbAltH))
            .ptr,
    );
    menus[0] = tv.Menu.init(
        tv.MenuItem.init("~N~ext menu", cmCycle, tv.keys.kbAltN)
            .chain(tv.MenuItem.initSubmenu("~M~enu One", tv.keys.kbAltM, m1_sub.ptr, null))
            .chain(tv.MenuItem.initSubmenu("~F~ile", tv.keys.kbAltF, m1_file.ptr, null))
            .ptr,
    ).ptr;

    // Menu 2: Next + Menu Two + Edit
    const m2_edit = tv.Menu.init(
        tv.MenuItem.init("Cu~t~", cmNothing, tv.keys.kbAltT)
            .chain(tv.MenuItem.init("~C~opy", cmNothing, tv.keys.kbAltC))
            .chain(tv.MenuItem.init("~P~aste", cmNothing, tv.keys.kbAltP))
            .ptr,
    );
    const m2_sub = tv.Menu.init(
        tv.MenuItem.init("~O~ne", cmOne, tv.keys.kbAltO)
            .chain(tv.MenuItem.init("~T~wo", cmTwo, tv.keys.kbAltT))
            .chain(tv.MenuItem.init("T~h~ree", cmThree, tv.keys.kbAltH))
            .ptr,
    );
    menus[1] = tv.Menu.init(
        tv.MenuItem.init("~N~ext menu", cmCycle, tv.keys.kbAltN)
            .chain(tv.MenuItem.initSubmenu("~M~enu Two", tv.keys.kbAltM, m2_sub.ptr, null))
            .chain(tv.MenuItem.initSubmenu("~E~dit", tv.keys.kbAltE, m2_edit.ptr, null))
            .ptr,
    ).ptr;

    // Menu 3: Next + Menu Three + Compile
    const m3_compile = tv.Menu.init(
        tv.MenuItem.init("~C~ompile", cmNothing, tv.keys.kbAltO)
            .chain(tv.MenuItem.init("~M~ake", cmNothing, tv.keys.kbAltT))
            .chain(tv.MenuItem.init("~L~ink", cmNothing, tv.keys.kbAltH))
            .chain(tv.MenuItem.init("~B~uild All", cmNothing, tv.keys.kbAltH))
            .ptr,
    );
    const m3_sub = tv.Menu.init(
        tv.MenuItem.init("~O~ne", cmOne, tv.keys.kbAltO)
            .chain(tv.MenuItem.init("~T~wo", cmTwo, tv.keys.kbAltT))
            .chain(tv.MenuItem.init("T~h~ree", cmThree, tv.keys.kbAltH))
            .ptr,
    );
    menus[2] = tv.Menu.init(
        tv.MenuItem.init("~N~ext menu", cmCycle, tv.keys.kbAltN)
            .chain(tv.MenuItem.initSubmenu("~M~enu Three", tv.keys.kbAltM, m3_sub.ptr, null))
            .chain(tv.MenuItem.initSubmenu("~C~ompile", tv.keys.kbAltC, m3_compile.ptr, null))
            .ptr,
    ).ptr;

    num_menus = 3;
}

const TestApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        const what = event.what();
        const cmd = event.command();

        if (what == tv.cmds.evCommand and cmd >= cmOne and cmd <= cmThree) {
            cur_menu = @as(usize, @intCast(cmd - cmOne)) % 3;
            switchMenu(cur_menu);
            event.clear();
        } else if (what == tv.cmds.evCommand and cmd == cmCycle) {
            cur_menu = (cur_menu + 1) % 3;
            switchMenu(cur_menu);
            event.clear();
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        buildMenus();
        // Create a TMultiMenu-like menubar using the bridge
        return tv.MenuBarBridge.init(r.withHeight(1), menus[0], &multiMenuHandleEvent);
    }
});

fn switchMenu(index: usize) void {
    if (tv.getMenuBar()) |mb| {
        tv.MenuBarBridge.setMenu(mb, menus[index]);
        tv.viewDrawView(mb);
    }
}

fn multiMenuHandleEvent(_: ?*anyopaque, event_ptr: ?*anyopaque) callconv(.c) void {
    const event: *tv.Event = @ptrCast(event_ptr);
    if (event.what() == tv.cmds.evBroadcast and event.command() == cmMMChangeMenu) {
        const idx = event.infoInt();
        if (idx >= 0 and idx < @as(c_int, @intCast(num_menus))) {
            const ui: usize = @intCast(idx);
            if (tv.getMenuBar()) |mb| {
                tv.MenuBarBridge.setMenu(mb, menus[ui]);
                tv.viewDrawView(mb);
            }
        }
        event.clear();
    }
    // Bridge always calls TMenuBar::handleEvent after this callback
}

pub fn main() void {
    var app = TestApp.init();
    app.run();
    app.deinit();
}
