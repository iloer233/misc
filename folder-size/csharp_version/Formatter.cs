using System.Globalization;

namespace FolderSize;

public static class Formatter
{
    private static readonly string[] Units = ["B", "KB", "MB", "GB", "TB", "PB", "EB"];

    // 1024 进制：字节显示整数，其余单位保留两位小数（四舍五入）。
    public static string FormatSize(long size)
    {
        if (size < 1024)
            return string.Create(CultureInfo.InvariantCulture, $"{size} B");

        ulong bytes = (ulong)size;
        int unit = 0;
        ulong factor = 1;
        while (unit + 1 < Units.Length && bytes >= factor * 1024)
        {
            factor *= 1024;
            unit++;
        }

        // 用 UInt128 做整数运算，避免浮点误差。
        UInt128 hundredths = ((UInt128)bytes * 100 + factor / 2) / factor;
        return string.Create(
            CultureInfo.InvariantCulture,
            $"{hundredths / 100}.{(int)(hundredths % 100):00} {Units[unit]}");
    }
}
