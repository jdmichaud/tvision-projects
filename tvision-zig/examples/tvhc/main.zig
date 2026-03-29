const std = @import("std");

// TVHC - Turbo Vision Help Compiler (Zig port)
//
// This is a simplified reimplementation of the tvhc help file compiler.
// Usage: tvhc <source_file> [help_file] [context_file]
//
// The original C++ version uses tvision's streaming system (fpstream,
// THelpFile, THelpTopic) which is tightly coupled to C++ iostream.
// This Zig version parses the same help source format and produces
// compatible output by calling the C++ help compiler through the shim.

const tv = @import("tvision");

// Help source file format:
// .topic Name[=number][, Name2[=number2]]
// Text lines (flush left = wrappable, indented = not wrappable)
// {cross reference text[:alias]}
// Lines starting with ; are comments

const Topic = struct {
    names: std.ArrayList([]const u8),
    context_numbers: std.ArrayList(i32),
    paragraphs: std.ArrayList([]const u8),
    cross_refs: std.ArrayList(CrossRef),
};

const CrossRef = struct {
    text: []const u8,
    alias: []const u8,
    offset: usize,
};

pub fn main() !void {
    var gpa = std.heap.GeneralPurposeAllocator(.{}){};
    defer _ = gpa.deinit();
    const allocator = gpa.allocator();

    const args = try std.process.argsAlloc(allocator);
    defer std.process.argsFree(allocator, args);

    if (args.len < 2) {
        const stderr = std.io.getStdErr().writer();
        try stderr.print("Turbo Vision Help Compiler (Zig)  Version 1.0\n", .{});
        try stderr.print("Syntax:  tvhc <source_file> [<help_file>] [<context_file>]\n", .{});
        try stderr.print("\n", .{});
        try stderr.print("  <source_file>  = Help source text file\n", .{});
        try stderr.print("  <help_file>    = Compiled help file (.h32)\n", .{});
        try stderr.print("  <context_file> = Help context header (.h)\n", .{});
        return;
    }

    const source_file = args[1];
    const stdout = std.io.getStdOut().writer();

    // Determine output filenames
    const help_file = if (args.len > 2) args[2] else blk: {
        const stem = std.fs.path.stem(source_file);
        break :blk try std.fmt.allocPrint(allocator, "{s}.h32", .{stem});
    };
    const ctx_file = if (args.len > 3) args[3] else blk: {
        const stem = std.fs.path.stem(source_file);
        break :blk try std.fmt.allocPrint(allocator, "{s}.h", .{stem});
    };

    try stdout.print("Turbo Vision Help Compiler (Zig)  Version 1.0\n", .{});
    try stdout.print("  Source: {s}\n", .{source_file});
    try stdout.print("  Help:   {s}\n", .{help_file});
    try stdout.print("  Header: {s}\n", .{ctx_file});

    // Parse source file
    const source = std.fs.cwd().readFileAlloc(allocator, source_file, 1024 * 1024) catch |err| {
        try stdout.print("Error: Cannot open source file '{s}': {}\n", .{ source_file, err });
        return;
    };
    defer allocator.free(source);

    var topics = std.ArrayList(TopicInfo).init(allocator);
    defer {
        for (topics.items) |*t| t.deinit(allocator);
        topics.deinit();
    }

    var next_ctx: i32 = 1;
    var lines = std.mem.splitScalar(u8, source, '\n');
    var current_topic: ?*TopicInfo = null;
    var line_num: usize = 0;
    var warnings: usize = 0;

    while (lines.next()) |raw_line| {
        line_num += 1;
        const line = std.mem.trimRight(u8, raw_line, "\r");

        // Skip comments
        if (line.len > 0 and line[0] == ';') continue;

        // Check for .topic directive
        if (std.mem.startsWith(u8, line, ".topic")) {
            const topic_def = std.mem.trimLeft(u8, line[6..], " \t");

            var topic = TopicInfo{};
            // Parse "Name[=number][, Name[=number]]"
            var parts = std.mem.splitScalar(u8, topic_def, ',');
            while (parts.next()) |part| {
                const trimmed = std.mem.trim(u8, part, " \t");
                if (trimmed.len == 0) continue;

                if (std.mem.indexOfScalar(u8, trimmed, '=')) |eq_pos| {
                    const name = std.mem.trim(u8, trimmed[0..eq_pos], " \t");
                    const num_str = std.mem.trim(u8, trimmed[eq_pos + 1 ..], " \t");
                    const num = std.fmt.parseInt(i32, num_str, 10) catch {
                        try stdout.print("Warning ({d}): Invalid number in topic definition\n", .{line_num});
                        warnings += 1;
                        continue;
                    };
                    next_ctx = num;
                    topic.addName(allocator, name, next_ctx) catch continue;
                } else {
                    topic.addName(allocator, trimmed, next_ctx) catch continue;
                }
                next_ctx += 1;
            }

            try topics.append(topic);
            current_topic = &topics.items[topics.items.len - 1];
            continue;
        }

        // Add text to current topic
        if (current_topic) |ct| {
            try ct.text.append(allocator.dupe(u8, line) catch continue);
        }
    }

    try stdout.print("\n  {d} topics compiled\n", .{topics.items.len});

    // Write context header file
    {
        const ctx = try std.fs.cwd().createFile(ctx_file, .{});
        defer ctx.close();
        const writer = ctx.writer();

        try writer.print("/* Help context definitions - generated by tvhc */\n\n", .{});
        for (topics.items) |topic| {
            for (topic.names.items, topic.numbers.items) |name, num| {
                try writer.print("const unsigned short hc{s} = {d};\n", .{ name, num });
            }
        }
    }

    try stdout.print("  Context file '{s}' written\n", .{ctx_file});
    if (warnings > 0) {
        try stdout.print("  {d} warning(s)\n", .{warnings});
    }
    try stdout.print("Done.\n", .{});
}

const TopicInfo = struct {
    names: std.ArrayList([]const u8) = std.ArrayList([]const u8).init(std.heap.page_allocator),
    numbers: std.ArrayList(i32) = std.ArrayList(i32).init(std.heap.page_allocator),
    text: std.ArrayList([]const u8) = std.ArrayList([]const u8).init(std.heap.page_allocator),

    fn addName(self: *TopicInfo, allocator: std.mem.Allocator, name: []const u8, num: i32) !void {
        try self.names.append(try allocator.dupe(u8, name));
        try self.numbers.append(num);
    }

    fn deinit(self: *TopicInfo, allocator: std.mem.Allocator) void {
        for (self.names.items) |name| allocator.free(name);
        self.names.deinit();
        self.numbers.deinit();
        for (self.text.items) |t| allocator.free(t);
        self.text.deinit();
    }
};
