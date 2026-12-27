const UNITS: [&str; 7] = ["B", "KB", "MB", "GB", "TB", "PB", "EB"];

// 1024 进制：字节显示整数，其余单位保留两位小数（四舍五入，用整数运算避免浮点误差）。
pub fn size(bytes: u64) -> String {
    if bytes < 1024 {
        return format!("{bytes} B");
    }

    let mut unit = 0usize;
    let mut factor: u64 = 1;
    while unit + 1 < UNITS.len() && bytes >= factor * 1024 {
        factor *= 1024;
        unit += 1;
    }

    let f = factor as u128;
    let hundredths = (bytes as u128 * 100 + f / 2) / f;
    format!(
        "{}.{:02} {}",
        hundredths / 100,
        hundredths % 100,
        UNITS[unit]
    )
}
