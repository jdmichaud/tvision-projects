# tvision-zig

Zig bindings for the [Turbo Vision](https://github.com/magiblot/tvision) C++ TUI framework.

Provides a C compatibility shim and an idiomatic Zig wrapper so you can build Turbo Vision applications entirely in Zig.

## Quick start

Add tvision-zig as a dependency in your `build.zig.zon`, then in `build.zig`:

```zig
const tv_dep = b.dependency("tvision-zig", .{ .target = target, .optimize = optimize });
exe.root_module.addImport("tvision", tv_dep.module("tvision"));
```

That's it -- link dependencies (tvision C++, shim, ncurses) are carried by the module automatically.

## Hello world

```zig
const tv = @import("tvision");

const HelloApp = tv.Application(struct {
    pub fn handleEvent(event: *tv.Event) void {
        if (event.isCommand(100)) {
            const d = tv.Dialog.init(tv.Rect.init(10, 3, 50, 12), "Hello!");
            d.insert(tv.StaticText.init(tv.Rect.init(3, 2, 37, 3), "Hello from Zig!"));
            d.insert(tv.Button.init(tv.Rect.init(15, 6, 25, 8), "OK", tv.cmds.cmOK, tv.cmds.bfDefault));
            _ = tv.appExecView(d.asView());
            d.destroy();
            event.clear();
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        return tv.SubMenu.init("~G~reet", tv.keys.kbAltG)
            .item("Say ~H~ello", 100, tv.keys.kbAltH)
            .item("E~x~it", tv.cmds.cmQuit, tv.keys.kbAltX)
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~Alt-X~ Exit", tv.keys.kbAltX, tv.cmds.cmQuit)
            .statusLine(r.bottomRow());
    }
});

pub fn main() void {
    var app = HelloApp.init();
    app.run();
    app.deinit();
}
```

## Examples

Eight ported examples from the original Turbo Vision demo suite:

| Example | Description |
|---------|-------------|
| `hello` | Menu, status line, modal dialog |
| `palette` | Custom color palettes |
| `mmenu` | Dynamic multi-menu switching |
| `tvdemo` | Full demo: puzzle, calendar, calculator, ASCII table, color dialog, file viewer |
| `tvedit` | Text editor with file open/save |
| `tvdir` | Directory browser with outline tree + file list |
| `tvforms` | Form-based data entry with input fields, checkboxes, radio buttons |
| `tvhc` | Help file compiler (CLI tool) |

Build and run:

```bash
zig build
./zig-out/bin/tvdemo
```

## Testing

```bash
# Idle-state comparison against C++ originals
bash test/compare.sh

# Interactive PTY tests (compare + assert modes)
zig build test-harness
bash test/run_pty_tests.sh

# See test/README.md for details on the testing approach
```

## Architecture

```
Zig application
  -> Zig wrapper (src/tvision.zig)
    -> @cImport C shim (src/shim/)
      -> C++ bridge classes
        -> tvision C++ library
```

The C++ shim uses bridge classes that store Zig function pointers for virtual method dispatch. The bridge always calls the base class after the Zig callback, so tvision's built-in behavior (window selection, dragging, event routing) works automatically.

## Zig version support

Requires Zig 0.14.1 or later. The underlying tvision package (`tvision-zig-pkg`) compiles on 0.14.1, 0.15.2, and master.

## License

Same license as the upstream [Turbo Vision](https://github.com/magiblot/tvision) project.
