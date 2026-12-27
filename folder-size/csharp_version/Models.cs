namespace FolderSize;

public sealed record FileEntry(string Name, long Size);

public sealed record TypeStat(string Label, long Bytes, long Count);

public sealed record ScanResult(
    long TotalBytes,
    long TotalFiles,
    long TotalFolders,
    IReadOnlyList<FileEntry> LargestFiles,
    IReadOnlyList<TypeStat> FileTypes);
