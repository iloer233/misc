UNITS = ("B", "KB", "MB", "GB", "TB", "PB", "EB")


# 1024 进制：字节显示整数，其余单位保留两位小数（四舍五入）。
def format_size(size: int) -> str:
    if size < 1024:
        return f"{size} B"

    unit = 0
    factor = 1
    while unit + 1 < len(UNITS) and size >= factor * 1024:
        factor *= 1024
        unit += 1

    hundredths = (size * 100 + factor // 2) // factor
    return f"{hundredths // 100}.{hundredths % 100:02d} {UNITS[unit]}"
