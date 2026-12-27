package main

const (
	topFileLimit = 5
	topTypeLimit = 5
)

type FileEntry struct {
	Name string
	Size int64
}

type TypeStat struct {
	Label string
	Bytes int64
	Count int64
}

type ScanResult struct {
	TotalBytes   int64
	TotalFiles   int64
	TotalFolders int64
	LargestFiles []FileEntry
	FileTypes    []TypeStat
}
