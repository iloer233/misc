namespace FolderSize;

public static class Scanner
{
    private const int TopFileLimit = 5;
    private const int TopTypeLimit = 5;

    public static ScanResult Scan(string root)
    {
        long totalBytes = 0;
        long totalFiles = 0;
        long totalFolders = 0;
        var largestFiles = new List<FileEntry>(TopFileLimit + 1);
        var types = new Dictionary<string, (long Bytes, long Count)>(StringComparer.Ordinal);

        // 用栈遍历目录，避免递归过深。
        var rootDir = new DirectoryInfo(root);
        var stack = new Stack<DirectoryInfo>();
        stack.Push(rootDir);

        while (stack.Count > 0)
        {
            DirectoryInfo dir = stack.Pop();

            List<FileSystemInfo> entries;
            try
            {
                entries = dir.EnumerateFileSystemInfos().ToList();
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            {
                if (ReferenceEquals(dir, rootDir))
                    throw;
                Console.Error.WriteLine($"Warning: cannot read directory: {dir.FullName}");
                continue;
            }

            foreach (FileSystemInfo entry in entries)
            {
                try
                {
                    FileAttributes attributes = entry.Attributes;

                    // 跳过符号链接和目录联接，避免循环和重复统计。
                    if ((attributes & FileAttributes.ReparsePoint) != 0)
                        continue;

                    if ((attributes & FileAttributes.Directory) != 0)
                    {
                        totalFolders++;
                        stack.Push((DirectoryInfo)entry);
                        continue;
                    }

                    var file = (FileInfo)entry;
                    long size = file.Length;
                    totalFiles++;
                    totalBytes += size;

                    string label = ExtensionLabel(file.Name);
                    types.TryGetValue(label, out (long Bytes, long Count) stat);
                    types[label] = (stat.Bytes + size, stat.Count + 1);

                    largestFiles.Add(new FileEntry(file.Name, size));
                    largestFiles.Sort((a, b) =>
                    {
                        int bySize = b.Size.CompareTo(a.Size);
                        return bySize != 0 ? bySize : string.CompareOrdinal(a.Name, b.Name);
                    });
                    if (largestFiles.Count > TopFileLimit)
                        largestFiles.RemoveAt(TopFileLimit);
                }
                catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
                {
                    Console.Error.WriteLine($"Warning: cannot access: {entry.FullName}");
                }
            }
        }

        var fileTypes = types
            .Select(pair => new TypeStat(pair.Key, pair.Value.Bytes, pair.Value.Count))
            .OrderByDescending(t => t.Bytes)
            .ThenByDescending(t => t.Count)
            .ThenBy(t => t.Label, StringComparer.Ordinal)
            .Take(TopTypeLimit)
            .ToList();

        return new ScanResult(totalBytes, totalFiles, totalFolders, largestFiles, fileTypes);
    }

    // 取文件名最后一个 "." 后面的部分作为扩展名并转 ASCII 小写；其余情况归为 (none)。
    private static string ExtensionLabel(string name)
    {
        int dot = name.LastIndexOf('.');
        if (dot <= 0 || dot == name.Length - 1)
            return "(none)";

        char[] chars = name[(dot + 1)..].ToCharArray();
        for (int i = 0; i < chars.Length; i++)
        {
            if (chars[i] >= 'A' && chars[i] <= 'Z')
                chars[i] = (char)(chars[i] + ('a' - 'A'));
        }
        return "." + new string(chars);
    }
}
