package main

import (
	"fmt"
	"strings"
)

// 生成完整报告文本；所有版本共用同一套排版格式。
func renderReport(directory string, result *ScanResult, elapsedSeconds float64) string {
	var b strings.Builder
	fmt.Fprintf(&b, "Directory: %s\n\n", directory)
	fmt.Fprintf(&b, "Total size: %s\n", formatSize(result.TotalBytes))
	fmt.Fprintf(&b, "Total files: %d\n", result.TotalFiles)
	fmt.Fprintf(&b, "Total folders: %d\n\n", result.TotalFolders)

	b.WriteString("Largest files:\n")
	if len(result.LargestFiles) == 0 {
		b.WriteString("  (none)\n")
	} else {
		for i, f := range result.LargestFiles {
			fmt.Fprintf(&b, "  %d.  %s  %s\n", i+1, formatSize(f.Size), f.Name)
		}
	}

	b.WriteString("\nFile types:\n")
	if len(result.FileTypes) == 0 {
		b.WriteString("  (none)\n")
	} else {
		for _, t := range result.FileTypes {
			fmt.Fprintf(&b, "  %-8s %6d files  %10s\n", t.Label, t.Count, formatSize(t.Bytes))
		}
	}

	fmt.Fprintf(&b, "\nScan time: %.2fs\n", elapsedSeconds)
	return b.String()
}
