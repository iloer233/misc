package main

import (
	"errors"
	"fmt"
	"os"
	"syscall"
	"time"
)

func main() {
	os.Exit(run())
}

func run() int {
	enableUTF8Console()

	if len(os.Args) != 2 {
		fmt.Fprintln(os.Stderr, "Usage: folder_size <directory>")
		return 1
	}
	root := os.Args[1]

	// 先检查根目录本身：不存在、不是文件夹、无法访问分别报错。
	info, err := os.Stat(root)
	if err != nil {
		if errors.Is(err, os.ErrNotExist) {
			fmt.Fprintf(os.Stderr, "Error: path does not exist: %s\n", root)
		} else {
			fmt.Fprintf(os.Stderr, "Error: cannot access path: %s\n", root)
		}
		return 1
	}
	if !info.IsDir() {
		fmt.Fprintf(os.Stderr, "Error: path is not a directory: %s\n", root)
		return 1
	}

	start := time.Now()
	result, err := Scan(root)
	elapsed := time.Since(start).Seconds()
	if err != nil {
		fmt.Fprintf(os.Stderr, "Error: cannot read directory: %s\n", root)
		return 1
	}

	fmt.Print(renderReport(root, result, elapsed))
	return 0
}

// Windows 控制台默认 GBK，切到 UTF-8 方便显示中文路径/文件名。
func enableUTF8Console() {
	kernel32 := syscall.NewLazyDLL("kernel32.dll")
	setConsoleOutputCP := kernel32.NewProc("SetConsoleOutputCP")
	_, _, _ = setConsoleOutputCP.Call(65001)
}
