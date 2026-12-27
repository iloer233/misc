package main

import (
	"fmt"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"syscall"
)

// Windows 的 FILE_ATTRIBUTE_REPARSE_POINT：符号链接、目录联接等都属于重解析点。
const fileAttributeReparsePoint = 0x400

func Scan(root string) (*ScanResult, error) {
	result := &ScanResult{}
	largest := make([]FileEntry, 0, topFileLimit+1)
	types := make(map[string]*TypeStat)

	stack := []string{root}
	for len(stack) > 0 {
		dir := stack[len(stack)-1]
		stack = stack[:len(stack)-1]

		entries, err := os.ReadDir(dir)
		if err != nil {
			if dir == root {
				return nil, err
			}
			fmt.Fprintf(os.Stderr, "Warning: cannot read directory: %s\n", dir)
			continue
		}

		for _, entry := range entries {
			name := entry.Name()
			path := filepath.Join(dir, name)

			// DirEntry.Info() 对应 Lstat，不会跟随符号链接。
			info, err := entry.Info()
			if err != nil {
				fmt.Fprintf(os.Stderr, "Warning: cannot access: %s\n", path)
				continue
			}

			// 跳过符号链接和目录联接，避免循环和重复统计。
			if isReparsePoint(info) {
				continue
			}

			if info.IsDir() {
				result.TotalFolders++
				stack = append(stack, path)
				continue
			}
			if !info.Mode().IsRegular() {
				continue
			}

			size := info.Size()
			result.TotalFiles++
			result.TotalBytes += size

			label := extensionLabel(name)
			stat := types[label]
			if stat == nil {
				stat = &TypeStat{Label: label}
				types[label] = stat
			}
			stat.Bytes += size
			stat.Count++

			largest = append(largest, FileEntry{Name: name, Size: size})
			sort.Slice(largest, func(i, j int) bool {
				if largest[i].Size != largest[j].Size {
					return largest[i].Size > largest[j].Size
				}
				return largest[i].Name < largest[j].Name
			})
			if len(largest) > topFileLimit {
				largest = largest[:topFileLimit]
			}
		}
	}

	fileTypes := make([]TypeStat, 0, len(types))
	for _, stat := range types {
		fileTypes = append(fileTypes, *stat)
	}
	sort.Slice(fileTypes, func(i, j int) bool {
		if fileTypes[i].Bytes != fileTypes[j].Bytes {
			return fileTypes[i].Bytes > fileTypes[j].Bytes
		}
		if fileTypes[i].Count != fileTypes[j].Count {
			return fileTypes[i].Count > fileTypes[j].Count
		}
		return fileTypes[i].Label < fileTypes[j].Label
	})
	if len(fileTypes) > topTypeLimit {
		fileTypes = fileTypes[:topTypeLimit]
	}

	result.LargestFiles = largest
	result.FileTypes = fileTypes
	return result, nil
}

func isReparsePoint(info os.FileInfo) bool {
	data, ok := info.Sys().(*syscall.Win32FileAttributeData)
	return ok && data.FileAttributes&fileAttributeReparsePoint != 0
}

// 取文件名最后一个 "." 后面的部分作为扩展名并转 ASCII 小写；其余情况归为 (none)。
func extensionLabel(name string) string {
	dot := strings.LastIndexByte(name, '.')
	if dot <= 0 || dot == len(name)-1 {
		return "(none)"
	}
	return "." + asciiLower(name[dot+1:])
}

func asciiLower(s string) string {
	b := []byte(s)
	for i, c := range b {
		if c >= 'A' && c <= 'Z' {
			b[i] = c + ('a' - 'A')
		}
	}
	return string(b)
}
