import sys

import requests

sys.stdout.reconfigure(encoding="utf-8")
print("正在请求:", "https://jsonplaceholder.typicode.com/posts/1")
resp = requests.get("https://jsonplaceholder.typicode.com/posts/1", timeout=15)
print("服务器返回状态码:", resp.status_code)
text = resp.content.decode("utf-8")
print(f"拉取成功，共 {len(text)} 个字符。")
with open("output.txt", "w", encoding="utf-8", newline="") as f:
    f.write(text)
print("已保存到:", "output.txt")
