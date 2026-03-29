const std = @import("std");
const tv = @import("tvision");
const Project = @import("project").Project;
const compile = @import("compile");
const progress_mod = @import("progress");
const Debugger = @import("debugger").Debugger;
const config = @import("config");
const find_proc = @import("find_proc");
const editor_bridge = @import("editor_bridge");
const watch_window = @import("watch_window");
const callstack_window = @import("callstack_window");

// ---- Key codes not yet in tvision-zig keys.zig ----

const kbCtrlF2: u16 = 0x5F00;
const kbCtrlF3: u16 = 0x6000;
const kbCtrlF4: u16 = 0x6100;
const kbCtrlF7: u16 = 0x6400;
const kbCtrlF8: u16 = 0x6500;
const kbCtrlF9: u16 = 0x6600;
const kbAltF5: u16 = 0x6C00;
const kbAltF9: u16 = 0x7000;
const kbCtrlP: u16 = 0x0010;

// ---- Custom command IDs ----
// Start from 1000 to avoid conflicts with tvision internal IDs (0-99, 500+)

const cmSaveAll: u16 = 1000;
const cmOsShell: u16 = 1001;
const cmHelp: u16 = 1002;

// Run menu
const cmRun: u16 = 1010;
const cmProgramReset: u16 = 1011;
const cmGoToCursor: u16 = 1012;
const cmTraceInto: u16 = 1013;
const cmStepOver: u16 = 1014;
const cmUserScreen: u16 = 1015;

// Compile menu
const cmCompile: u16 = 1020;
const cmMake: u16 = 1021;

// Options menu
const cmOptCompiler: u16 = 1030;
const cmOptLinker: u16 = 1031;
const cmOptEnvironment: u16 = 1032;
const cmOptDirectories: u16 = 1033;
const cmOptParameters: u16 = 1034;

// Debug menu
const cmEvaluate: u16 = 1040;
const cmCallStack: u16 = 1041;
const cmFindProcedure: u16 = 1042;

// Break/Watch menu
const cmAddWatch: u16 = 1050;
const cmDeleteWatch: u16 = 1051;
const cmEditWatch: u16 = 1052;
const cmRemoveAllWatches: u16 = 1053;
const cmToggleBreakpoint: u16 = 1054;
const cmClearAllBreakpoints: u16 = 1055;
const cmViewNextBreakpoint: u16 = 1056;

// ---- Global state ----

var gpa = std.heap.GeneralPurposeAllocator(.{}){};
var project: ?Project = null;
var debugger: Debugger = undefined;
var debugger_initialized = false;

// ---- Application ----

const TurboZigApp = tv.Application(struct {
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
            cmSaveAll => {
                saveAllEditors();
                event.clear();
            },
            cmOsShell => {
                osShell();
                event.clear();
            },
            cmCompile, cmMake => {
                doCompile();
                event.clear();
            },
            cmRun => {
                doRun();
                event.clear();
            },
            cmUserScreen => {
                userScreen();
                event.clear();
            },
            cmOptParameters => {
                parametersDialog();
                event.clear();
            },
            cmOptCompiler, cmOptLinker, cmOptEnvironment, cmOptDirectories => {
                _ = tv.messageBox("Not yet implemented.", tv.mfInformation | tv.mfOKButton);
                event.clear();
            },
            cmTraceInto => {
                doDebugAction(.trace_into);
                event.clear();
            },
            cmStepOver => {
                doDebugAction(.step_over);
                event.clear();
            },
            cmGoToCursor => {
                doDebugAction(.go_to_cursor);
                event.clear();
            },
            cmProgramReset => {
                doDebugAction(.reset);
                event.clear();
            },
            cmToggleBreakpoint => {
                doToggleBreakpoint();
                event.clear();
            },
            cmAddWatch => {
                doAddWatch();
                event.clear();
            },
            cmEvaluate => {
                doEvaluate();
                event.clear();
            },
            cmCallStack => {
                doCallStack();
                event.clear();
            },
            cmHelp => {
                showHelp();
                event.clear();
            },
            cmFindProcedure => {
                findProcedureDialog();
                event.clear();
            },
            cmDeleteWatch, cmEditWatch, cmRemoveAllWatches,
            cmClearAllBreakpoints, cmViewNextBreakpoint => {
                _ = tv.messageBox("Not yet implemented.", tv.mfInformation | tv.mfOKButton);
                event.clear();
            },
            else => {},
        }
    }

    pub fn idle() void {
        // Poll active compilation (updates the progress dialog)
        _ = compile.pollCompilation();

        if (debugger_initialized and debugger.isActive()) {
            if (debugger.poll()) {
                if (debugger.isStopped() and debugger.current_file.len > 0) {
                    editor_bridge.setExecutionBar(debugger.current_file, debugger.current_line);
                } else if (debugger.isRunning()) {
                    editor_bridge.clearExecutionBar();
                }
            }
        }
    }

    pub fn initMenuBar(r: tv.Rect) *anyopaque {
        const file = tv.SubMenu.init("~F~ile", tv.keys.kbAltF)
            .itemWithHint("~L~oad", tv.cmds.cmOpen, tv.keys.kbF3, "F3")
            .item("~N~ew", tv.cmds.cmNew, tv.keys.kbNoKey)
            .itemWithHint("~S~ave", tv.cmds.cmSave, tv.keys.kbF2, "F2")
            .item("S~a~ve all", cmSaveAll, tv.keys.kbNoKey)
            .line()
            .item("~O~S Shell", cmOsShell, tv.keys.kbNoKey)
            .itemWithHint("~Q~uit", tv.cmds.cmQuit, tv.keys.kbAltX, "Alt-X");

        const run = tv.SubMenu.init("~R~un", tv.keys.kbAltR)
            .itemWithHint("~R~un", cmRun, kbCtrlF9, "Ctrl-F9")
            .itemWithHint("~P~rogram Reset", cmProgramReset, kbCtrlF2, "Ctrl-F2")
            .itemWithHint("~G~o to Cursor", cmGoToCursor, tv.keys.kbF4, "F4")
            .itemWithHint("~T~race Into", cmTraceInto, tv.keys.kbF7, "F7")
            .itemWithHint("~S~tep Over", cmStepOver, tv.keys.kbF8, "F8")
            .itemWithHint("~U~ser Screen", cmUserScreen, kbAltF5, "Alt-F5");

        const comp = tv.SubMenu.init("~C~ompile", tv.keys.kbAltC)
            .itemWithHint("~C~ompile", cmCompile, kbAltF9, "Alt-F9")
            .itemWithHint("~M~ake", cmMake, tv.keys.kbF9, "F9");

        const options = tv.SubMenu.init("~O~ptions", tv.keys.kbAltO)
            .item("~C~ompiler", cmOptCompiler, tv.keys.kbNoKey)
            .item("~L~inker", cmOptLinker, tv.keys.kbNoKey)
            .item("~E~nvironment", cmOptEnvironment, tv.keys.kbNoKey)
            .item("~D~irectories", cmOptDirectories, tv.keys.kbNoKey)
            .item("~P~arameters", cmOptParameters, tv.keys.kbNoKey);

        const debug = tv.SubMenu.init("~D~ebug", tv.keys.kbAltD)
            .itemWithHint("~E~valuate", cmEvaluate, kbCtrlF4, "Ctrl-F4")
            .itemWithHint("~C~all Stack", cmCallStack, kbCtrlF3, "Ctrl-F3")
            .itemWithHint("~F~ind Procedure", cmFindProcedure, kbCtrlP, "Ctrl-P");

        const breakwatch = tv.SubMenu.init("~B~reak/Watch", tv.keys.kbAltB)
            .itemWithHint("~A~dd Watch", cmAddWatch, kbCtrlF7, "Ctrl-F7")
            .item("~D~elete Watch", cmDeleteWatch, tv.keys.kbNoKey)
            .item("~E~dit Watch", cmEditWatch, tv.keys.kbNoKey)
            .item("~R~emove All Watches", cmRemoveAllWatches, tv.keys.kbNoKey)
            .line()
            .itemWithHint("~T~oggle Breakpoint", cmToggleBreakpoint, kbCtrlF8, "Ctrl-F8")
            .item("~C~lear All Breakpoints", cmClearAllBreakpoints, tv.keys.kbNoKey)
            .item("~V~iew Next Breakpoint", cmViewNextBreakpoint, tv.keys.kbNoKey);

        return file.chain(run).chain(comp).chain(options).chain(debug).chain(breakwatch)
            .menuBar(r.withHeight(1));
    }

    pub fn initStatusLine(r: tv.Rect) *anyopaque {
        return tv.StatusDef.init(0, 0xFFFF)
            .item("~F1~ Help", tv.keys.kbF1, cmHelp)
            .item("~F2~ Zoom", tv.keys.kbF2, tv.cmds.cmZoom)
            .item("~F6~ Switch", tv.keys.kbF6, tv.cmds.cmNext)
            .item("~F7~ Trace", tv.keys.kbF7, cmTraceInto)
            .item("~F8~ Step", tv.keys.kbF8, cmStepOver)
            .item("~F9~ Make", tv.keys.kbF9, cmMake)
            .item("~F10~ Menu", tv.keys.kbF10, tv.cmds.cmMenu)
            .statusLine(r.bottomRow());
    }
});

// ---- File operations ----

fn openEditor(filename: ?[*:0]const u8) void {
    const desk = tv.desktop();
    const size = tv.viewGetSize(desk.ptr);
    const bounds = tv.Rect.init(0, 0, size.x, size.y);
    const win = tv.EditWindow.init(bounds, filename, tv.wnNoNumber) orelse return;
    const valid = tv.appValidView(win) orelse return;
    desk.insert(valid);

    // Auto-detect project from the loaded file
    if (filename) |f| {
        detectProject(std.mem.span(f));
    }
}

fn fileOpen() void {
    const dlg = tv.FileDialog.init(
        "*.zig",
        "Load file",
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

fn saveAllEditors() void {
    // Send cmSave to every open EditWindow
    tv.desktopForEach(&saveEditorCallback, null);
}

fn saveEditorCallback(view: ?*anyopaque, _: ?*anyopaque) callconv(.c) c_int {
    const v = view orelse return 0;
    if (tv.editorIsEditWindow(v)) {
        _ = tv.message(v, tv.cmds.evCommand, tv.cmds.cmSave, null);
    }
    return 0;
}

fn osShell() void {
    tv.appDosShell();
}

// ---- Project detection ----

fn detectProject(file_path: []const u8) void {
    const allocator = gpa.allocator();
    if (project != null) return;

    const root = Project.findRoot(allocator, file_path) orelse return;
    defer allocator.free(root);
    project = Project.open(allocator, root) catch return;

    // Load saved configuration
    var loaded = config.load(allocator, root);
    defer loaded.deinit();
    if (loaded.config.parameters.len > 0) {
        if (project.?.parameters.len > 0) allocator.free(project.?.parameters);
        project.?.parameters = allocator.dupe(u8, loaded.config.parameters) catch "";
    }
}

fn saveConfig() void {
    const allocator = gpa.allocator();
    const proj = &(project orelse return);

    const cfg = config.Config{
        .parameters = proj.parameters,
    };
    const sess = config.Session{};

    config.save(allocator, proj.root_dir, cfg, sess) catch {};
}

// ---- Compile operations ----

fn doCompile() void {
    const allocator = gpa.allocator();

    if (project == null) {
        _ = tv.messageBox("No project open.\nLoad a .zig file first.", tv.mfError | tv.mfOKButton);
        return;
    }

    var result = compile.buildWithProgress(allocator, &project.?, &.{}, onProgress) catch {
        _ = tv.messageBox("Failed to start compilation.", tv.mfError | tv.mfOKButton);
        return;
    };
    defer result.deinit();

    // The compile dialog already showed "Compile successful/FAILED. Press any key".
    // Only show error details if there were parsed errors.
    if (!result.success and result.errors.len > 0) {
        showCompileResult(&result);
    }
}

fn doRun() void {
    const allocator = gpa.allocator();

    if (project == null) {
        _ = tv.messageBox("No project open.\nLoad a .zig file first.", tv.mfError | tv.mfOKButton);
        return;
    }

    // Build first
    var result = compile.buildWithProgress(allocator, &project.?, &.{}, onProgress) catch {
        _ = tv.messageBox("Failed to start compilation.", tv.mfError | tv.mfOKButton);
        return;
    };
    defer result.deinit();

    if (!result.success) {
        showCompileResult(&result);
        return;
    }

    // Run the program: build + run via zig build run
    // Use dosShell-style execution: the program takes over the terminal
    runProgram(allocator);
}

fn runProgram(allocator: std.mem.Allocator) void {
    _ = allocator;
    const proj = &project.?;

    // Find the first executable target from the build graph
    const exe_name = for (proj.compile_steps) |cs| {
        if (std.mem.eql(u8, cs.kind, "exe")) break cs.name;
    } else {
        _ = tv.messageBox("No executable target found.", tv.mfError | tv.mfOKButton);
        return;
    };

    // Execute the binary directly: <root>/zig-out/bin/<exe>
    var cmd_buf: [2048]u8 = undefined;
    const params = proj.parameters;
    const cmd = if (params.len > 0)
        std.fmt.bufPrint(&cmd_buf, "cd \"{s}\" && ./zig-out/bin/{s} {s}; echo; echo \"Press Enter to return to Turbo Zig...\"; read\x00", .{
            proj.root_dir, exe_name, params,
        }) catch return
    else
        std.fmt.bufPrint(&cmd_buf, "cd \"{s}\" && ./zig-out/bin/{s}; echo; echo \"Press Enter to return to Turbo Zig...\"; read\x00", .{
            proj.root_dir, exe_name,
        }) catch return;

    _ = tv.appShellExec(@ptrCast(cmd.ptr));
}

fn userScreen() void {
    tv.appSuspend();
    // The normal terminal screen is now visible (program's last output).
    // Wait for a keypress, then resume.
    const c = @cImport(@cInclude("unistd.h"));
    var buf: [1]u8 = undefined;
    _ = c.read(0, &buf, 1);
    tv.appResume();
}

fn parametersDialog() void {
    if (project == null) {
        _ = tv.messageBox("No project open.", tv.mfError | tv.mfOKButton);
        return;
    }

    const d = tv.Dialog.init(tv.Rect.init(15, 5, 65, 12), "Parameters");
    d.insert(tv.StaticText.init(tv.Rect.init(2, 2, 48, 3), "Command-line parameters for Run:"));

    const input = tv.InputLine.init(tv.Rect.init(2, 3, 48, 4), 256);
    // Pre-fill with current parameters
    if (project.?.parameters.len > 0) {
        var param_buf: [256]u8 = undefined;
        const plen = @min(project.?.parameters.len, 255);
        @memcpy(param_buf[0..plen], project.?.parameters[0..plen]);
        param_buf[plen] = 0;
        tv.InputLine.setData(input, @ptrCast(&param_buf));
    }
    d.insert(input);
    d.insert(tv.Button.init(tv.Rect.init(10, 5, 22, 7), "~O~K", tv.cmds.cmOK, tv.cmds.bfDefault));
    d.insert(tv.Button.init(tv.Rect.init(26, 5, 38, 7), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));

    const result = tv.desktop().execView(d.asView());
    if (result == tv.cmds.cmOK) {
        const data = tv.InputLine.getData(input);
        const allocator = gpa.allocator();
        if (project.?.parameters.len > 0) {
            allocator.free(project.?.parameters);
        }
        project.?.parameters = allocator.dupe(u8, std.mem.span(data)) catch "";
    }
    d.destroy();
}

// ---- Debug operations ----

const DebugAction = enum { trace_into, step_over, go_to_cursor, reset };

fn ensureDebugSession() bool {
    const allocator = gpa.allocator();
    if (project == null) {
        _ = tv.messageBox("No project open.", tv.mfError | tv.mfOKButton);
        return false;
    }
    if (!debugger_initialized) {
        debugger = Debugger.init(allocator);
        debugger_initialized = true;
    }
    if (!debugger.isActive()) {
        // Build first
        var result = compile.buildWithProgress(allocator, &project.?, &.{}, null) catch {
            _ = tv.messageBox("Failed to compile.", tv.mfError | tv.mfOKButton);
            return false;
        };
        defer result.deinit();
        if (!result.success) {
            showCompileResult(&result);
            return false;
        }
        debugger.start(&project.?) catch {
            _ = tv.messageBox("Failed to start debugger.\nIs GDB installed?", tv.mfError | tv.mfOKButton);
            return false;
        };
    }
    return true;
}

fn doDebugAction(action: DebugAction) void {
    if (!ensureDebugSession()) return;

    switch (action) {
        .trace_into => {
            if (debugger.isStopped()) {
                editor_bridge.clearExecutionBar();
                debugger.traceInto() catch |e| {
                    showDebugError(e);
                };
            } else if (!debugger.isActive()) {
                debugger.run() catch |e| {
                    showDebugError(e);
                };
            }
        },
        .step_over => {
            if (debugger.isStopped()) {
                editor_bridge.clearExecutionBar();
                debugger.stepOver() catch |e| {
                    showDebugError(e);
                };
            } else if (!debugger.isActive()) {
                debugger.run() catch |e| {
                    showDebugError(e);
                };
            }
        },
        .go_to_cursor => {
            const info = editor_bridge.findActiveEditor() orelse {
                _ = tv.messageBox("No editor window focused.", tv.mfInformation | tv.mfOKButton);
                return;
            };
            editor_bridge.clearExecutionBar();
            debugger.goToCursor(info.filename, info.line) catch |e| {
                showDebugError(e);
            };
        },
        .reset => {
            if (debugger.isActive()) {
                editor_bridge.clearExecutionBar();
                debugger.programReset() catch {};
                _ = tv.messageBox("Program reset.", tv.mfInformation | tv.mfOKButton);
            }
        },
    }
}

fn doToggleBreakpoint() void {
    const info = editor_bridge.findActiveEditor() orelse {
        _ = tv.messageBox("No editor window focused.", tv.mfInformation | tv.mfOKButton);
        return;
    };
    if (!ensureDebugSession()) return;
    debugger.toggleBreakpoint(info.filename, info.line) catch |e| {
        showDebugError(e);
    };
}

fn doAddWatch() void {
    const d = tv.Dialog.init(tv.Rect.init(15, 6, 65, 12), "Add Watch");
    d.insert(tv.StaticText.init(tv.Rect.init(2, 2, 48, 3), "Expression to watch:"));
    const input = tv.InputLine.init(tv.Rect.init(2, 3, 48, 4), 256);
    d.insert(input);
    d.insert(tv.Button.init(tv.Rect.init(12, 4, 24, 6), "~O~K", tv.cmds.cmOK, tv.cmds.bfDefault));
    d.insert(tv.Button.init(tv.Rect.init(26, 4, 38, 6), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));

    const result = tv.desktop().execView(d.asView());
    if (result == tv.cmds.cmOK) {
        const data = tv.InputLine.getData(input);
        const expr = std.mem.span(data);
        if (expr.len > 0 and ensureDebugSession()) {
            debugger.addWatch(expr) catch {
                _ = tv.messageBox("Failed to add watch.", tv.mfError | tv.mfOKButton);
            };
            if (!watch_window.isVisible()) watch_window.create();
        }
    }
    d.destroy();
}

fn doEvaluate() void {
    const d = tv.Dialog.init(tv.Rect.init(10, 4, 70, 15), "Evaluate/Modify");
    d.insert(tv.StaticText.init(tv.Rect.init(2, 2, 58, 3), "Expression:"));
    const expr_input = tv.InputLine.init(tv.Rect.init(2, 3, 58, 4), 256);
    d.insert(expr_input);
    d.insert(tv.StaticText.init(tv.Rect.init(2, 5, 58, 6), "Result:"));
    const result_text = tv.StaticText.init(tv.Rect.init(2, 6, 58, 7), "");
    d.insert(result_text);
    d.insert(tv.Button.init(tv.Rect.init(8, 8, 24, 10), "~E~valuate", tv.cmds.cmOK, tv.cmds.bfDefault));
    d.insert(tv.Button.init(tv.Rect.init(28, 8, 40, 10), "~C~lose", tv.cmds.cmCancel, tv.cmds.bfNormal));

    // For now, show the dialog — evaluation requires an active debug session
    _ = tv.desktop().execView(d.asView());
    d.destroy();
}

fn doCallStack() void {
    callstack_window.toggle();
}

// ---- Help ----

fn showHelp() void {
    const d = tv.Dialog.init(tv.Rect.init(10, 2, 70, 22), "Turbo Zig Help");
    d.insert(tv.StaticText.init(tv.Rect.init(2, 2, 58, 17),
        \\Turbo Zig - A Zig IDE
        \\
        \\File:   F3 Load  F2 Save  Alt-X Quit
        \\Edit:   Open files in editor windows
        \\
        \\Compile:
        \\  Alt-F9  Compile    F9  Make
        \\
        \\Run:
        \\  Ctrl-F9 Run        Alt-F5 User Screen
        \\
        \\Debug:
        \\  F7 Trace Into      F8 Step Over
        \\  F4 Go to Cursor    Ctrl-F2 Reset
        \\  Ctrl-F8 Toggle Breakpoint
        \\  Ctrl-F7 Add Watch  Ctrl-F4 Evaluate
        \\  Ctrl-F3 Call Stack Ctrl-P Find Proc
    ));
    d.insert(tv.Button.init(tv.Rect.init(24, 17, 36, 19), "~O~K", tv.cmds.cmOK, tv.cmds.bfDefault));
    _ = tv.desktop().execView(d.asView());
    d.destroy();
}

// ---- Find Procedure ----

fn findProcedureDialog() void {
    if (project == null) {
        _ = tv.messageBox("No project open.", tv.mfError | tv.mfOKButton);
        return;
    }

    const d = tv.Dialog.init(tv.Rect.init(15, 6, 65, 12), "Find Procedure");
    d.insert(tv.StaticText.init(tv.Rect.init(2, 2, 48, 3), "Procedure/function name:"));
    const input = tv.InputLine.init(tv.Rect.init(2, 3, 48, 4), 256);
    d.insert(input);
    d.insert(tv.Button.init(tv.Rect.init(12, 4, 24, 6), "~F~ind", tv.cmds.cmOK, tv.cmds.bfDefault));
    d.insert(tv.Button.init(tv.Rect.init(26, 4, 38, 6), "Cancel", tv.cmds.cmCancel, tv.cmds.bfNormal));

    const result = tv.desktop().execView(d.asView());
    if (result == tv.cmds.cmOK) {
        const data = tv.InputLine.getData(input);
        const name = std.mem.span(data);
        if (name.len > 0) {
            const allocator = gpa.allocator();
            const matches = find_proc.findProcedure(allocator, project.?.root_dir, name) catch {
                _ = tv.messageBox("Search failed.", tv.mfError | tv.mfOKButton);
                d.destroy();
                return;
            };
            defer find_proc.freeMatches(allocator, matches);

            if (matches.len == 0) {
                var msg_buf: [256]u8 = undefined;
                const msg = std.fmt.bufPrint(&msg_buf, "\"{s}\" not found.", .{name}) catch "Not found.";
                msg_buf[msg.len] = 0;
                _ = tv.messageBox(@ptrCast(msg.ptr), tv.mfInformation | tv.mfOKButton);
            } else {
                // Open the first match
                editor_bridge.openFileAtLine(matches[0].file, matches[0].line);
                if (matches.len > 1) {
                    var msg_buf: [256]u8 = undefined;
                    const msg = std.fmt.bufPrint(&msg_buf, "Found {d} matches. Showing first.", .{matches.len}) catch "";
                    msg_buf[msg.len] = 0;
                    _ = tv.messageBox(@ptrCast(msg.ptr), tv.mfInformation | tv.mfOKButton);
                }
            }
        }
    }
    d.destroy();
}

fn showDebugError(err: anyerror) void {
    var buf: [256]u8 = undefined;
    const msg = std.fmt.bufPrint(&buf, "Debug error: {s}", .{@errorName(err)}) catch return;
    buf[msg.len] = 0;
    _ = tv.messageBox(@ptrCast(msg.ptr), tv.mfError | tv.mfOKButton);
}

fn onProgress(state: *const progress_mod.ProgressState) bool {
    _ = state;
    return true;
}

fn showCompileResult(result: *compile.CompileResult) void {
    if (result.success) {
        _ = tv.messageBox("Compilation successful.", tv.mfInformation | tv.mfOKButton);
    } else if (result.errors.len > 0) {
        const err = result.errors[0];
        // Navigate to the error location
        if (project) |*proj| {
            // Build absolute path if the error path is relative
            var path_buf: [512]u8 = undefined;
            const full_path = std.fmt.bufPrint(&path_buf, "{s}/{s}", .{
                proj.root_dir, err.file,
            }) catch err.file;
            editor_bridge.openFileAtLine(full_path, err.line);
        }
        // Show the error message
        var msg_buf: [512]u8 = undefined;
        const msg = std.fmt.bufPrint(&msg_buf, "{s}:{d}:{d}\n{s}", .{
            err.file, err.line, err.column, err.message,
        }) catch "Compilation failed.";
        msg_buf[msg.len] = 0;
        _ = tv.messageBox(@ptrCast(msg.ptr), tv.mfError | tv.mfOKButton);
    } else {
        _ = tv.messageBox("Compilation failed.\nSee output for details.", tv.mfError | tv.mfOKButton);
    }
}

// ---- Entry point ----

pub fn main() void {
    var app = TurboZigApp.init();
    app.run();
    app.deinit();

    saveConfig();
    if (debugger_initialized) debugger.deinit();
    if (project) |*p| p.deinit();
}
