package main

import (
	"fmt"
	"io"
	"net/http"
	"os"
	"unicode/utf8"
)

func main() {
	fmt.Println("正在请求: https://jsonplaceholder.typicode.com/posts/1")
	resp, _ := http.Get("https://jsonplaceholder.typicode.com/posts/1")
	defer resp.Body.Close()
	fmt.Println("服务器返回状态码:", resp.StatusCode)
	body, _ := io.ReadAll(resp.Body)
	fmt.Println("拉取成功，共", utf8.RuneCount(body), "个字符。")
	_ = os.WriteFile("output.txt", body, 0o644)
	fmt.Println("已保存到: output.txt")
}
