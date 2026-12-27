"""从公开 API 拉取一段文本，并保存到本地文件。

运行方式：在本目录下执行 `python fetch_api_text.py`
依赖第三方库 requests（你系统里的 Python 已安装），比 urllib 写法短很多。
"""

import sys

import requests

# 想换接口或输出文件，改这里即可。
API_URL = "https://jsonplaceholder.typicode.com/posts/1"
OUTPUT_PATH = "output.txt"
TIMEOUT_SECONDS = 15


def main() -> int:
    # Windows 下输出被重定向（管道/文件）时，默认按 GBK 编码，这里统一成 UTF-8；
    # line_buffering=True 让每行立刻输出，避免出错时 stderr 抢先于 stdout。
    sys.stdout.reconfigure(encoding="utf-8", line_buffering=True)
    sys.stderr.reconfigure(encoding="utf-8")

    print("正在请求:", API_URL)

    # 发 GET 请求。requests 不像 urllib 那样对 4xx/5xx 直接抛异常，
    # 网络层错误、超时、SSL 失败等会抛 RequestException 的子类。
    try:
        resp = requests.get(API_URL, timeout=TIMEOUT_SECONDS)
    except requests.exceptions.Timeout as exc:
        print("出错: 请求超时:", exc, file=sys.stderr)
        return 1
    except requests.exceptions.RequestException as exc:
        print("出错: 发送请求失败:", exc, file=sys.stderr)
        return 1

    # with resp: 结束时自动释放连接（等价于 finally 里调用 resp.close()）。
    with resp:
        # 先打印状态码，再检查状态码，和另外几个版本顺序一致。
        print("服务器返回状态码:", resp.status_code)
        try:
            resp.raise_for_status()  # 4xx / 5xx 时抛 HTTPError，其他情况什么也不做
        except requests.exceptions.HTTPError as exc:
            print("出错: 服务器返回错误状态码:", resp.status_code, file=sys.stderr)
            print("详情:", exc, file=sys.stderr)
            return 1

        raw = resp.content

    # 按 UTF-8 解码，失败（比如服务端返回了非文本内容）就报错退出。
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        print("出错: 响应内容不是合法的 UTF-8 文本:", exc, file=sys.stderr)
        return 1

    # Python 的 len(str) 数的是字符个数，和 Rust 的 chars().count() 含义一致。
    print(f"拉取成功，共 {len(text)} 个字符。")

    # newline="" 表示不要自动把 \n 转成 Windows 的 \r\n，
    # 这样存下来的文件和 Rust / Go / Zig 版逐字节一致。
    try:
        with open(OUTPUT_PATH, "w", encoding="utf-8", newline="") as f:
            f.write(text)
    except OSError as exc:
        print("出错: 写入文件失败:", exc, file=sys.stderr)
        return 1

    print("已保存到:", OUTPUT_PATH)
    return 0


if __name__ == "__main__":
    sys.exit(main())
