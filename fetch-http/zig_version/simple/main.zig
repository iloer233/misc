// Zig 版「不带错误处理」的最小写法，和上一级 main.zig 功能相同。
// 运行：在本目录（zig_version）执行 `zig run simple/main.zig`
// 说明：Zig 编译器强制要求处理可能出错的操作，所以这里用 `try` 把错误
// 直接抛给运行时报错退出，不再自己判断状态码、校验 UTF-8 或打印错误信息。

const std = @import("std");
const builtin = @import("builtin");

// Windows 控制台默认 GBK(936)，先切到 UTF-8 才能正常显示中文。
extern "kernel32" fn SetConsoleOutputCP(code_page: std.os.windows.UINT) callconv(.winapi) std.os.windows.BOOL;

pub fn main(init: std.process.Init) !void {
    if (builtin.os.tag == .windows) _ = SetConsoleOutputCP(65001);

    const io = init.io;
    var stdout_buffer: [1024]u8 = undefined;
    var stdout_writer = std.Io.File.stdout().writer(io, &stdout_buffer);
    const stdout = &stdout_writer.interface;
    defer stdout.flush() catch {};

    var client: std.http.Client = .{ .allocator = init.gpa, .io = io };
    defer client.deinit();

    try stdout.print("正在请求: {s}\n", .{"https://jsonplaceholder.typicode.com/posts/1"});

    var body: std.Io.Writer.Allocating = .init(init.gpa);
    defer body.deinit();

    const result = try client.fetch(.{
        .location = .{ .url = "https://jsonplaceholder.typicode.com/posts/1" },
        .response_writer = &body.writer,
    });
    try stdout.print("服务器返回状态码: {d}\n", .{@intFromEnum(result.status)});

    const bytes = body.written();
    try stdout.print("拉取成功，共 {d} 个字符。\n", .{try std.unicode.utf8CountCodepoints(bytes)});

    try std.Io.Dir.cwd().writeFile(io, .{ .sub_path = "output.txt", .data = bytes });
    try stdout.print("已保存到: output.txt\n", .{});
}
