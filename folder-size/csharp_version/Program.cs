using System.Diagnostics;
using System.Globalization;
using System.Text;
using FolderSize;

// 统一控制台/重定向输出为 UTF-8（无 BOM）、LF 换行，并固定数字格式不受系统区域影响。
Console.OutputEncoding = new UTF8Encoding(false);
var utf8 = new UTF8Encoding(false);
Console.SetOut(new StreamWriter(Console.OpenStandardOutput(), utf8) { AutoFlush = true, NewLine = "\n" });
Console.SetError(new StreamWriter(Console.OpenStandardError(), utf8) { AutoFlush = true, NewLine = "\n" });
CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

if (args.Length != 1)
{
    Console.Error.WriteLine("Usage: folder_size <directory>");
    return 1;
}

string root = args[0];
// 先检查根目录本身：不存在、不是文件夹分别报错。
if (File.Exists(root))
{
    Console.Error.WriteLine($"Error: path is not a directory: {root}");
    return 1;
}
if (!Directory.Exists(root))
{
    Console.Error.WriteLine($"Error: path does not exist: {root}");
    return 1;
}

var stopwatch = Stopwatch.StartNew();
ScanResult result;
try
{
    result = Scanner.Scan(root);
}
catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
{
    Console.Error.WriteLine($"Error: cannot read directory: {root}");
    return 1;
}
stopwatch.Stop();

Console.Out.Write(Report.Render(root, result, stopwatch.Elapsed.TotalSeconds));
return 0;
