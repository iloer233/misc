use crate::format;
use crate::model::ScanResult;

// 生成完整报告文本；所有版本共用同一套排版格式。
pub fn render(directory: &str, result: &ScanResult, elapsed_secs: f64) -> String {
    let mut out = String::new();
    out.push_str(&format!("Directory: {directory}\n\n"));
    out.push_str(&format!(
        "Total size: {}\n",
        format::size(result.total_bytes)
    ));
    out.push_str(&format!("Total files: {}\n", result.total_files));
    out.push_str(&format!("Total folders: {}\n\n", result.total_folders));

    out.push_str("Largest files:\n");
    if result.largest_files.is_empty() {
        out.push_str("  (none)\n");
    } else {
        for (i, file) in result.largest_files.iter().enumerate() {
            out.push_str(&format!(
                "  {}.  {}  {}\n",
                i + 1,
                format::size(file.size),
                file.name
            ));
        }
    }

    out.push_str("\nFile types:\n");
    if result.file_types.is_empty() {
        out.push_str("  (none)\n");
    } else {
        for stat in &result.file_types {
            out.push_str(&format!(
                "  {:<8} {:>6} files  {:>10}\n",
                stat.label,
                stat.count,
                format::size(stat.bytes)
            ));
        }
    }

    out.push_str(&format!("\nScan time: {elapsed_secs:.2}s\n"));
    out
}
