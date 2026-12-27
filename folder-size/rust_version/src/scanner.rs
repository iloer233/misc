use std::collections::HashMap;
use std::fs;
use std::io;
use std::path::{Path, PathBuf};

use crate::model::{FileEntry, ScanResult, TypeStat, TOP_FILES, TOP_TYPES};

// Windows 的 FILE_ATTRIBUTE_REPARSE_POINT：符号链接、目录联接等都属于重解析点。
const FILE_ATTRIBUTE_REPARSE_POINT: u32 = 0x400;

pub fn scan(root: &Path) -> io::Result<ScanResult> {
    let mut total_bytes = 0u64;
    let mut total_files = 0u64;
    let mut total_folders = 0u64;
    let mut largest_files: Vec<FileEntry> = Vec::with_capacity(TOP_FILES + 1);
    let mut types: HashMap<String, (u64, u64)> = HashMap::new();

    // 手动用栈遍历目录，避免递归过深，也不跟随链接目录。
    let mut stack: Vec<PathBuf> = vec![root.to_path_buf()];
    while let Some(dir) = stack.pop() {
        let read_dir = match fs::read_dir(&dir) {
            Ok(rd) => rd,
            Err(e) if dir.as_path() == root => return Err(e),
            Err(_) => {
                eprintln!("Warning: cannot read directory: {}", dir.display());
                continue;
            }
        };

        for entry in read_dir {
            let entry = match entry {
                Ok(e) => e,
                Err(_) => {
                    eprintln!("Warning: cannot read directory: {}", dir.display());
                    break;
                }
            };
            let path = entry.path();
            // Windows 上 DirEntry::metadata() 直接复用目录枚举返回的 WIN32_FIND_DATAW，
            // 不会为每个文件重新打开句柄；同样不跟随符号链接。
            let meta = match entry.metadata() {
                Ok(m) => m,
                Err(_) => {
                    eprintln!("Warning: cannot access: {}", path.display());
                    continue;
                }
            };

            // 跳过符号链接和目录联接，避免循环和重复统计。
            if is_reparse_point(&meta) {
                continue;
            }

            if meta.is_dir() {
                total_folders += 1;
                stack.push(path);
            } else if meta.is_file() {
                let size = meta.len();
                let name = entry.file_name().to_string_lossy().into_owned();

                total_files += 1;
                total_bytes += size;

                let stat = types.entry(extension_label(&name)).or_insert((0, 0));
                stat.0 += size;
                stat.1 += 1;

                largest_files.push(FileEntry { name, size });
                largest_files
                    .sort_by(|a, b| b.size.cmp(&a.size).then_with(|| a.name.cmp(&b.name)));
                if largest_files.len() > TOP_FILES {
                    largest_files.truncate(TOP_FILES);
                }
            }
        }
    }

    let mut file_types: Vec<TypeStat> = types
        .into_iter()
        .map(|(label, (bytes, count))| TypeStat { label, bytes, count })
        .collect();
    file_types.sort_by(|a, b| {
        b.bytes
            .cmp(&a.bytes)
            .then_with(|| b.count.cmp(&a.count))
            .then_with(|| a.label.cmp(&b.label))
    });
    file_types.truncate(TOP_TYPES);

    Ok(ScanResult {
        total_bytes,
        total_files,
        total_folders,
        largest_files,
        file_types,
    })
}

#[cfg(windows)]
fn is_reparse_point(meta: &fs::Metadata) -> bool {
    use std::os::windows::fs::MetadataExt;
    meta.file_attributes() & FILE_ATTRIBUTE_REPARSE_POINT != 0
}

#[cfg(not(windows))]
fn is_reparse_point(meta: &fs::Metadata) -> bool {
    meta.file_type().is_symlink()
}

// 取文件名最后一个 "." 后面的部分作为扩展名并转 ASCII 小写；
// 没有扩展名、以 "." 开头且没有其它点（如 .gitignore）、以 "." 结尾时归为 (none)。
fn extension_label(name: &str) -> String {
    let Some(dot) = name.rfind('.') else {
        return "(none)".to_string();
    };
    if dot == 0 || dot == name.len() - 1 {
        return "(none)".to_string();
    }
    format!(".{}", name[dot + 1..].to_ascii_lowercase())
}
