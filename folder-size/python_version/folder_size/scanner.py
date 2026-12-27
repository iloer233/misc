import os
import stat
import sys

from .models import TOP_FILES, TOP_TYPES, FileEntry, ScanResult, TypeStat


def scan(root: str) -> ScanResult:
    total_size = 0
    total_files = 0
    total_folders = 0
    largest: list[FileEntry] = []
    types: dict[str, list[int]] = {}  # 扩展名 -> [总字节数, 文件数]

    # 手动用栈遍历目录，避免递归过深，也不跟随链接目录。
    stack = [root]
    while stack:
        directory = stack.pop()
        try:
            with os.scandir(directory) as it:
                entries = list(it)
        except OSError:
            if directory == root:
                raise
            print(f"Warning: cannot read directory: {directory}", file=sys.stderr)
            continue

        for entry in entries:
            try:
                st = entry.stat(follow_symlinks=False)
            except OSError:
                print(f"Warning: cannot access: {entry.path}", file=sys.stderr)
                continue

            # 跳过符号链接和目录联接，避免循环和重复统计。
            if st.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                continue

            if stat.S_ISDIR(st.st_mode):
                total_folders += 1
                stack.append(entry.path)
            elif stat.S_ISREG(st.st_mode):
                size = st.st_size
                total_files += 1
                total_size += size

                label = extension_label(entry.name)
                type_stat = types.setdefault(label, [0, 0])
                type_stat[0] += size
                type_stat[1] += 1

                largest.append(FileEntry(entry.name, size))
                largest.sort(key=lambda f: (-f.size, f.name))
                del largest[TOP_FILES:]

    file_types = [
        TypeStat(label, values[0], values[1]) for label, values in types.items()
    ]
    file_types.sort(key=lambda t: (-t.total_size, -t.count, t.label))

    return ScanResult(
        total_size=total_size,
        total_files=total_files,
        total_folders=total_folders,
        largest_files=largest,
        file_types=file_types[:TOP_TYPES],
    )


# 取文件名最后一个 "." 后面的部分作为扩展名并转 ASCII 小写；其余情况归为 (none)。
def extension_label(name: str) -> str:
    dot = name.rfind(".")
    if dot <= 0 or dot == len(name) - 1:
        return "(none)"
    suffix = name[dot + 1 :]
    lowered = "".join(chr(ord(c) + 32) if "A" <= c <= "Z" else c for c in suffix)
    return "." + lowered
