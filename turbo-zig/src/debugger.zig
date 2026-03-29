const std = @import("std");
const gdbmi = @import("gdbmi");
const Project = @import("project").Project;

/// Debug session state.
pub const Debugger = struct {
    allocator: std.mem.Allocator,
    gdb: gdbmi.GdbMi,
    state: State,
    /// Current execution position.
    current_file: []const u8,
    current_line: u32,
    current_func: []const u8,
    /// Breakpoints: maps "file:line" → GDB breakpoint number.
    breakpoints: std.StringHashMap(u32),
    /// Watch expressions: maps var-object name → expression string.
    watches: std.ArrayList(Watch),
    /// Last stop reason.
    stop_reason: []const u8,
    /// Pending records from GDB.
    pending_records: std.ArrayList(gdbmi.Record),

    pub const State = enum {
        idle, // no debug session active
        running, // program is executing
        stopped, // program stopped at a breakpoint/step
    };

    pub const Watch = struct {
        var_name: []const u8, // GDB var-object name (e.g., "watch1")
        expression: []const u8, // user's expression
        value: []const u8, // current value
        in_scope: bool,
    };

    pub fn init(allocator: std.mem.Allocator) Debugger {
        return .{
            .allocator = allocator,
            .gdb = gdbmi.GdbMi.init(allocator),
            .state = .idle,
            .current_file = "",
            .current_line = 0,
            .current_func = "",
            .breakpoints = std.StringHashMap(u32).init(allocator),
            .watches = std.ArrayList(Watch).init(allocator),
            .stop_reason = "",
            .pending_records = std.ArrayList(gdbmi.Record).init(allocator),
        };
    }

    pub fn deinit(self: *Debugger) void {
        self.stop();
        self.breakpoints.deinit();
        for (self.watches.items) |w| {
            self.allocator.free(w.var_name);
            self.allocator.free(w.expression);
            if (w.value.len > 0) self.allocator.free(w.value);
        }
        self.watches.deinit();
        self.pending_records.deinit();
        self.freePositionStrings();
    }

    fn freePositionStrings(self: *Debugger) void {
        if (self.current_file.len > 0) self.allocator.free(self.current_file);
        if (self.current_func.len > 0) self.allocator.free(self.current_func);
        if (self.stop_reason.len > 0) self.allocator.free(self.stop_reason);
        self.current_file = "";
        self.current_func = "";
        self.stop_reason = "";
        self.current_line = 0;
    }

    /// Start a debug session for the given project.
    pub fn start(self: *Debugger, project: *const Project) !void {
        if (self.state != .idle) self.stop();

        // Find the first executable compile step
        const exe_name = for (project.compile_steps) |cs| {
            if (std.mem.eql(u8, cs.kind, "exe")) break cs.name;
        } else {
            return error.NoExecutableTarget;
        };

        // Build the path to the executable
        var path_buf: [1024]u8 = undefined;
        const exe_path = std.fmt.bufPrint(&path_buf, "{s}/zig-out/bin/{s}", .{
            project.root_dir, exe_name,
        }) catch return error.PathTooLong;

        try self.gdb.start(exe_path, project.root_dir);
        self.state = .stopped;
    }

    /// Stop the debug session.
    pub fn stop(self: *Debugger) void {
        self.gdb.stop();
        self.state = .idle;
        self.freePositionStrings();
    }

    /// Poll GDB for new events. Call this from the idle callback.
    /// Returns true if there were interesting state changes.
    pub fn poll(self: *Debugger) bool {
        if (self.state == .idle) return false;

        self.pending_records.clearRetainingCapacity();
        self.gdb.poll(&self.pending_records) catch return false;

        var changed = false;
        for (self.pending_records.items) |record| {
            switch (record) {
                .exec_async => |a| {
                    if (std.mem.eql(u8, a.class, "stopped")) {
                        self.handleStopped(a.body);
                        changed = true;
                    } else if (std.mem.eql(u8, a.class, "running")) {
                        self.state = .running;
                        changed = true;
                    }
                },
                else => {},
            }
        }
        return changed;
    }

    fn handleStopped(self: *Debugger, body: []const u8) void {
        self.state = .stopped;
        const ev = gdbmi.parseStoppedEvent(body);

        self.freePositionStrings();
        self.current_file = self.allocator.dupe(u8, ev.file) catch "";
        self.current_line = ev.line;
        self.current_func = self.allocator.dupe(u8, ev.func) catch "";
        self.stop_reason = self.allocator.dupe(u8, ev.reason) catch "";
    }

    // ---- Debug actions ----

    pub fn run(self: *Debugger) !void {
        _ = try self.gdb.execRun();
        self.state = .running;
    }

    pub fn continueExec(self: *Debugger) !void {
        _ = try self.gdb.execContinue();
        self.state = .running;
    }

    pub fn stepOver(self: *Debugger) !void {
        _ = try self.gdb.execNext();
        self.state = .running;
    }

    pub fn traceInto(self: *Debugger) !void {
        _ = try self.gdb.execStep();
        self.state = .running;
    }

    pub fn goToCursor(self: *Debugger, file: []const u8, line: u32) !void {
        var buf: [512]u8 = undefined;
        const loc = std.fmt.bufPrint(&buf, "{s}:{d}", .{ file, line }) catch return error.PathTooLong;
        _ = try self.gdb.breakInsertTemp(loc);
        _ = try self.gdb.execContinue();
        self.state = .running;
    }

    pub fn programReset(self: *Debugger) !void {
        _ = try self.gdb.execKill();
        self.freePositionStrings();
        self.state = .stopped;
    }

    pub fn toggleBreakpoint(self: *Debugger, file: []const u8, line: u32) !void {
        var key_buf: [512]u8 = undefined;
        const key = std.fmt.bufPrint(&key_buf, "{s}:{d}", .{ file, line }) catch return;
        const key_owned = try self.allocator.dupe(u8, key);

        if (self.breakpoints.get(key)) |bp_num| {
            // Remove existing breakpoint
            _ = try self.gdb.breakDelete(bp_num);
            _ = self.breakpoints.remove(key);
            self.allocator.free(key_owned);
        } else {
            // Add new breakpoint
            var loc_buf: [512]u8 = undefined;
            const loc = std.fmt.bufPrint(&loc_buf, "{s}:{d}", .{ file, line }) catch return;
            _ = try self.gdb.breakInsert(loc);
            try self.breakpoints.put(key_owned, 0); // TODO: parse bp number from response
        }
    }

    pub fn addWatch(self: *Debugger, expression: []const u8) !void {
        var name_buf: [32]u8 = undefined;
        const name = std.fmt.bufPrint(&name_buf, "w{d}", .{self.watches.items.len}) catch return;
        _ = try self.gdb.varCreate(name, expression);

        try self.watches.append(.{
            .var_name = try self.allocator.dupe(u8, name),
            .expression = try self.allocator.dupe(u8, expression),
            .value = "",
            .in_scope = true,
        });
    }

    pub fn evaluate(self: *Debugger, expression: []const u8) !u32 {
        return try self.gdb.dataEvaluateExpression(expression);
    }

    pub fn getCallStack(self: *Debugger) !u32 {
        return try self.gdb.stackListFrames();
    }

    pub fn isActive(self: *const Debugger) bool {
        return self.state != .idle;
    }

    pub fn isStopped(self: *const Debugger) bool {
        return self.state == .stopped;
    }

    pub fn isRunning(self: *const Debugger) bool {
        return self.state == .running;
    }
};
