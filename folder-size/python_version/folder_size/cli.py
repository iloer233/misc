import os
import stat
import sys
import time

from .report import render_report
from .scanner import scan


def _configure_console() -> None:
    # 重定向到文件时也统一输出 UTF-8（LF 换行），避免 Windows 默认 GBK/CRLF 造成差异。
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace", newline="\n")


def main() -> int:
    _configure_console()

    args = sys.argv[1:]
    if len(args) != 1:
        print("Usage: folder_size <directory>", file=sys.stderr)
        return 1

    root = args[0]
    # 先检查根目录本身：不存在、不是文件夹、无法访问分别报错。
    try:
        st = os.stat(root)
    except FileNotFoundError:
        print(f"Error: path does not exist: {root}", file=sys.stderr)
        return 1
    except OSError:
        print(f"Error: cannot access path: {root}", file=sys.stderr)
        return 1
    if not stat.S_ISDIR(st.st_mode):
        print(f"Error: path is not a directory: {root}", file=sys.stderr)
        return 1

    start = time.perf_counter()
    try:
        result = scan(root)
    except OSError:
        print(f"Error: cannot read directory: {root}", file=sys.stderr)
        return 1
    elapsed = time.perf_counter() - start

    sys.stdout.write(render_report(root, result, elapsed))
    return 0
