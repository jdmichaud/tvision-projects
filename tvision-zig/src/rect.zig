const c = @import("c.zig");

pub const Point = struct {
    x: i32,
    y: i32,
};

pub const Rect = struct {
    a: Point,
    b: Point,

    pub fn init(ax: i32, ay: i32, bx: i32, by: i32) Rect {
        return .{
            .a = .{ .x = ax, .y = ay },
            .b = .{ .x = bx, .y = by },
        };
    }

    pub fn withHeight(self: Rect, h: i32) Rect {
        return .{
            .a = self.a,
            .b = .{ .x = self.b.x, .y = self.a.y + h },
        };
    }

    pub fn bottomRow(self: Rect) Rect {
        return .{
            .a = .{ .x = self.a.x, .y = self.b.y - 1 },
            .b = self.b,
        };
    }

    pub fn toC(self: Rect) c.TVRect {
        return .{
            .ax = self.a.x,
            .ay = self.a.y,
            .bx = self.b.x,
            .by = self.b.y,
        };
    }

    pub fn fromC(r: c.TVRect) Rect {
        return .{
            .a = .{ .x = r.ax, .y = r.ay },
            .b = .{ .x = r.bx, .y = r.by },
        };
    }
};
