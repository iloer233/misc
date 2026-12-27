pub const TOP_FILES: usize = 5;
pub const TOP_TYPES: usize = 5;

pub struct FileEntry {
    pub name: String,
    pub size: u64,
}

pub struct TypeStat {
    pub label: String,
    pub bytes: u64,
    pub count: u64,
}

pub struct ScanResult {
    pub total_bytes: u64,
    pub total_files: u64,
    pub total_folders: u64,
    pub largest_files: Vec<FileEntry>,
    pub file_types: Vec<TypeStat>,
}
