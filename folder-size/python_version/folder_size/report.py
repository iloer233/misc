from .formatter import format_size
from .models import ScanResult


# 生成完整报告文本；所有版本共用同一套排版格式。
def render_report(directory: str, result: ScanResult, elapsed_seconds: float) -> str:
    lines = [
        f"Directory: {directory}",
        "",
        f"Total size: {format_size(result.total_size)}",
        f"Total files: {result.total_files}",
        f"Total folders: {result.total_folders}",
        "",
        "Largest files:",
    ]
    if result.largest_files:
        for rank, file in enumerate(result.largest_files, start=1):
            lines.append(f"  {rank}.  {format_size(file.size)}  {file.name}")
    else:
        lines.append("  (none)")

    lines += ["", "File types:"]
    if result.file_types:
        for item in result.file_types:
            lines.append(
                f"  {item.label:<8} {item.count:>6} files  {format_size(item.total_size):>10}"
            )
    else:
        lines.append("  (none)")

    lines += ["", f"Scan time: {elapsed_seconds:.2f}s"]
    return "\n".join(lines) + "\n"
