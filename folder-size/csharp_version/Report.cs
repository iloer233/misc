using System.Globalization;
using System.Text;

namespace FolderSize;

public static class Report
{
    // 生成完整报告文本；所有版本共用同一套排版格式。
    public static string Render(string directory, ScanResult result, double elapsedSeconds)
    {
        var sb = new StringBuilder();
        sb.Append(CultureInfo.InvariantCulture, $"Directory: {directory}\n\n");
        sb.Append(CultureInfo.InvariantCulture, $"Total size: {Formatter.FormatSize(result.TotalBytes)}\n");
        sb.Append(CultureInfo.InvariantCulture, $"Total files: {result.TotalFiles}\n");
        sb.Append(CultureInfo.InvariantCulture, $"Total folders: {result.TotalFolders}\n\n");

        sb.Append("Largest files:\n");
        if (result.LargestFiles.Count == 0)
        {
            sb.Append("  (none)\n");
        }
        else
        {
            for (int i = 0; i < result.LargestFiles.Count; i++)
            {
                FileEntry file = result.LargestFiles[i];
                sb.Append(CultureInfo.InvariantCulture,
                    $"  {i + 1}.  {Formatter.FormatSize(file.Size)}  {file.Name}\n");
            }
        }

        sb.Append("\nFile types:\n");
        if (result.FileTypes.Count == 0)
        {
            sb.Append("  (none)\n");
        }
        else
        {
            foreach (TypeStat item in result.FileTypes)
            {
                sb.Append(CultureInfo.InvariantCulture,
                    $"  {item.Label,-8} {item.Count,6} files  {Formatter.FormatSize(item.Bytes),10}\n");
            }
        }

        sb.Append(CultureInfo.InvariantCulture, $"\nScan time: {elapsedSeconds:F2}s\n");
        return sb.ToString();
    }
}
