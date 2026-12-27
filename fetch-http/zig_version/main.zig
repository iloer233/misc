// Zig 版：从公开 API 拉取一段文本，并保存到本地文件。
// 运行方式：在本目录下执行 `zig run main.zig`（Zig 0.17.1）
//
// 说明：和 Rust / Go / Python 版一样用标准做法处理错误（错误联合 + try），
// 但 Zig 0.17 的 std.http.Client.fetch 目前没有直接设置“请求超时”的选项，
// 所以这里没有 15 秒超时，其余逻辑（状态码检查、UTF-8 校验、写文件）都一致。

const std = @import("std");
const builtin = @import("builtin");

// Windows 控制台默认代码页是 936（GBK），而 Zig 的 stdout 直接写出 UTF-8 字节，
// 控制台按 GBK 解码就会把中文显示成乱码。
// SetConsoleOutputCP(65001) 把当前控制台的输出代码页切到 UTF-8。
// 它只影响终端显示，重定向到文件/管道时本来就是 UTF-8，不受影响。
extern "kernel32" fn SetConsoleOutputCP(code_page: std.os.windows.UINT) callconv(.winapi) std.os.windows.BOOL;

// 想换接口或输出文件，改这里即可。
const api_url = "https://jsonplaceholder.typicode.com/posts/1";
const output_path = "output.txt";

pub fn main(init: std.process.Init) void {
    // 在任何中文输出之前，先把 Windows 控制台输出代码页设为 UTF-8。
    if (builtin.os.tag == .windows) _ = SetConsoleOutputCP(65001);

    run(init) catch |err| {
        // std.debug.print 无条件输出到 stderr；{t} 打印错误/枚举的名字。
        std.debug.print("出错: {t}\n", .{err});
        std.process.exit(1);
    };
}

fn run(init: std.process.Init) !void {
    const io = init.io; // Zig 0.17 的 IO 接口，网络、文件、打印都要传它
    const gpa = init.gpa; // 通用内存分配器，需要动态内存的地方用它

    // stdout 是带缓冲的：先写进 1KB 缓冲区，最后 flush 才真正输出。
    var stdout_buffer: [1024]u8 = undefined;
    var stdout_writer = std.Io.File.stdout().writer(io, &stdout_buffer);
    const stdout = &stdout_writer.interface;
    defer stdout.flush() catch {};

    // 创建 HTTP 客户端。Zig 0.17 直接写结构体字面量，没有专门的 init 函数。
    var client: std.http.Client = .{ .allocator = gpa, .io = io };
    defer client.deinit(); // 保证函数退出时释放连接池和证书缓存

    try stdout.print("正在请求: {s}\n", .{api_url});

    // 用“可增长的 Writer”把响应体收集到内存里，替代手动 ArrayList。
    var body: std.Io.Writer.Allocating = .init(gpa);
    defer body.deinit();

    // 发请求并等响应。TLS 证书校验、重定向跟随都由标准库完成；
    // 4xx/5xx 不会在这里报错，只体现在 result.status 里。
    const result = client.fetch(.{
        .location = .{ .url = api_url },
        .response_writer = &body.writer,
    }) catch |err| {
        // 连接失败、DNS 失败、证书失败、读取中断等都会走到这里
        std.debug.print("出错: 发送请求失败: {t}\n", .{err});
        return err;
    };

    // Status 是枚举，转成整数再比较和打印。
    const status_code = @intFromEnum(result.status);
    try stdout.print("服务器返回状态码: {d}\n", .{status_code});
    if (status_code >= 400) {
        std.debug.print("出错: 服务器返回错误状态码: {d}\n", .{status_code});
        return error.HttpStatusError;
    }

    // 读完的响应体是字节切片 []u8，先校验是不是合法 UTF-8，再按字符（码点）计数。
    const bytes = body.written();
    if (!std.unicode.utf8ValidateSlice(bytes)) {
        std.debug.print("出错: 响应内容不是合法的 UTF-8 文本\n", .{});
        return error.InvalidUtf8;
    }
    const char_count = try std.unicode.utf8CountCodepoints(bytes);
    try stdout.print("拉取成功，共 {d} 个字符。\n", .{char_count});

    // 在当前目录创建（或覆盖）output.txt 并写入全部内容；失败会返回错误。
    std.Io.Dir.cwd().writeFile(io, .{
        .sub_path = output_path,
        .data = bytes,
    }) catch |err| {
        std.debug.print("出错: 写入文件失败: {t}\n", .{err});
        return err;
    };

    try stdout.print("已保存到: {s}\n", .{output_path});
}
