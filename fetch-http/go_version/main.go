// 从公开 API 拉取一段文本，并保存到本地文件。
// 运行方式：在本目录下执行 `go run .`
package main

import (
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"time"
	"unicode/utf8"
)

// 想换接口或输出文件，改这里即可。
const (
	apiURL         = "https://jsonplaceholder.typicode.com/posts/1"
	outputPath     = "output.txt"
	timeoutSeconds = 15
)

// main 只负责把错误打印出来并设置非零退出码，具体逻辑放在 run 里。
func main() {
	if err := run(); err != nil {
		fmt.Fprintln(os.Stderr, "出错:", err)
		os.Exit(1)
	}
}

func run() error {
	// 带超时的 HTTP 客户端，避免网络不通时一直卡住。
	client := &http.Client{Timeout: timeoutSeconds * time.Second}

	fmt.Println("正在请求:", apiURL)

	// 构造 GET 请求。
	req, err := http.NewRequest(http.MethodGet, apiURL, nil)
	if err != nil {
		return fmt.Errorf("构造请求失败: %w", err)
	}

	// 发送请求。Go 里 err 必须显式检查，没有 Rust 的 ? 那种语法糖。
	resp, err := client.Do(req)
	if err != nil {
		return fmt.Errorf("发送请求失败: %w", err)
	}
	// 响应体用完必须关闭，defer 保证函数返回前一定执行。
	defer resp.Body.Close()

	// 先打印状态码，再判断是否出错，和 Rust 版顺序一致。
	fmt.Println("服务器返回状态码:", resp.StatusCode)
	if resp.StatusCode >= 400 {
		return fmt.Errorf("服务器返回错误状态码: %d", resp.StatusCode)
	}

	// 一次性读完整个响应体。
	body, err := io.ReadAll(resp.Body)
	if err != nil {
		return fmt.Errorf("读取响应内容失败: %w", err)
	}

	// Go 的 string 不保证是合法 UTF-8，这里显式校验一下。
	if !utf8.Valid(body) {
		return errors.New("响应内容不是合法的 UTF-8 文本")
	}
	text := string(body)

	// RuneCountInString 统计的是字符（rune）数，不是字节数。
	// 对比：len(text) 是字节数；Rust 的 text.chars().count() 和 Python 的 len(text) 都按字符算。
	fmt.Printf("拉取成功，共 %d 个字符。\n", utf8.RuneCountInString(text))

	// 0o644 是 Linux 下的文件权限；Windows 上基本被忽略，写个常见值即可。
	if err := os.WriteFile(outputPath, body, 0o644); err != nil {
		return fmt.Errorf("写入文件失败: %w", err)
	}

	fmt.Println("已保存到:", outputPath)
	return nil
}
