// C 版「不带错误处理」的最小写法，和上一级 main.c 功能相同。
// 运行：在本目录（c_version）执行 `simple\simple.exe`
// 编译：gcc -Os -s -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -o simple/simple.exe simple/main.c -lwinhttp
//
// 所有 API 返回值都不检查：断网 / 404 / 写文件失败时可能直接崩溃或写出错误内容。

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <winhttp.h>

int main(void)
{
    SetConsoleOutputCP(CP_UTF8);

    printf("正在请求: https://jsonplaceholder.typicode.com/posts/1\n");

    HINTERNET session = WinHttpOpen(L"simple/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET connect = WinHttpConnect(session, L"jsonplaceholder.typicode.com",
                                       INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", L"/posts/1", NULL,
                                           WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           WINHTTP_FLAG_SECURE);
    WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                       WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(request, NULL);

    DWORD status = 0, status_size = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
                        WINHTTP_NO_HEADER_INDEX);
    printf("服务器返回状态码: %lu\n", (unsigned long)status);

    // 读响应体，不检查返回值；按 UTF-8 首字节计数（不校验合法性）。
    unsigned char *body = NULL;
    size_t len = 0, chars = 0;

    for (;;)
    {
        unsigned char tmp[8192];
        DWORD read = 0;
        WinHttpReadData(request, tmp, sizeof(tmp), &read);
        if (read == 0)
            break;

        body = realloc(body, len + read);
        memcpy(body + len, tmp, read);
        for (DWORD i = 0; i < read; i++)
        {
            if ((tmp[i] & 0xC0) != 0x80)
                chars++; // 非续字节就算一个字符
        }
        len += read;
    }

    printf("拉取成功，共 %zu 个字符。\n", chars);

    FILE *f = fopen("output.txt", "wb");
    fwrite(body, 1, len, f);
    fclose(f);

    printf("已保存到: output.txt\n");

    // 这里也不释放句柄和内存，进程退出时由系统回收。
    return 0;
}
