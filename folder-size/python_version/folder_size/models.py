from dataclasses import dataclass

TOP_FILES = 5
TOP_TYPES = 5


@dataclass(frozen=True)
class FileEntry:
    name: str
    size: int


@dataclass(frozen=True)
class TypeStat:
    label: str
    total_size: int
    count: int


@dataclass(frozen=True)
class ScanResult:
    total_size: int
    total_files: int
    total_folders: int
    largest_files: list[FileEntry]
    file_types: list[TypeStat]
