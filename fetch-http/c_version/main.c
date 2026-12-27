// C 版：从公开 API 拉取一段文本，并保存到本地文件。
// 和 Go / Python / Zig / Rust 的完整版功能一致：带 15 秒超时、状态码检查、
// UTF-8 校验、按字符计数，每步都检查错误。
//
// HTTP(S) 由 libcurl 完成（8.24.0，官方 Windows mingw 构建，静态链接）。
// 依赖放在 third_party/curl/ 下，不依赖系统里预装 libcurl。
//
// 编译（MinGW gcc）见同目录 build.bat 或 README 说明。
// 运行：
//   .\fetch_api_text.exe

#include <curl/curl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 想换接口或输出文件，改这里即可。
#define API_URL "https://jsonplaceholder.typicode.com/posts/1"
#define OUTPUT_PATH "output.txt"
#define TIMEOUT_MS 15000L

// 存响应体的动态缓冲区，由 libcurl 的写回调不断往里追加数据。
typedef struct {
    unsigned char *data;
    size_t len;
    size_t cap;
    int out_of_memory;
} Buffer;

// 设置 libcurl 选项的统一封装：任何一步设置失败都打印原因并跳到 cleanup。
#define SETOPT(opt, value) do { \
    CURLcode rc_ = curl_easy_setopt(curl, opt, value); \
    if (rc_ != CURLE_OK) { \
        fprintf(stderr, "出错: 设置 %s 失败: %s\n", #opt, curl_easy_strerror(rc_)); \
        goto cleanup; \
    } \
} while (0)

// libcurl 每收到一块响应数据就调用一次这个函数。
// 返回“实际处理了多少字节”，返回 0 会让 curl_easy_perform 报 CURLE_WRITE_ERROR。
static size_t write_callback(char *ptr, size_t size, size_t nmemb, void *userdata) {
    Buffer *buf = userdata;
    size_t n = size * nmemb;

    if (buf->len + n > buf->cap) {
        size_t new_cap = buf->cap ? buf->cap * 2 : 8192;
        while (new_cap < buf->len + n) new_cap *= 2;

        unsigned char *p = realloc(buf->data, new_cap);
        if (!p) {
            buf->out_of_memory = 1;
            return 0;  // 中止传输并把内存不足标记带出去
        }
        buf->data = p;
        buf->cap = new_cap;
    }

    memcpy(buf->data + buf->len, ptr, n);
    buf->len += n;
    return n;
}

// 校验一段字节是不是合法 UTF-8，并返回字符（Unicode 码点）个数；非法返回 -1。
// 等价于 Rust 的 text.chars().count() 之前的 UTF-8 检查、Python 的 decode("utf-8")。
static long long utf8_count(const unsigned char *s, size_t len) {
    long long count = 0;
    size_t i = 0;

    while (i < len) {
        unsigned char c = s[i];
        size_t n;
        unsigned int cp;

        if (c < 0x80) {
            n = 1;
            cp = c;
        } else if ((c & 0xE0) == 0xC0) {
            n = 2;
            cp = c & 0x1F;
        } else if ((c & 0xF0) == 0xE0) {
            n = 3;
            cp = c & 0x0F;
        } else if ((c & 0xF8) == 0xF0) {
            n = 4;
            cp = c & 0x07;
        } else {
            return -1;  // 不允许的起始字节
        }

        if (i + n > len) return -1;  // 文字被截断了

        for (size_t j = 1; j < n; j++) {
            unsigned char cc = s[i + j];
            if ((cc & 0xC0) != 0x80) return -1;  // 后续字节必须以 10 开头
            cp = (cp << 6) | (cc & 0x3F);
        }

        // 拒绝过长编码、代理区码点和超出 Unicode 范围的码点
        if (n == 2 && cp < 0x80) return -1;
        if (n == 3 && cp < 0x800) return -1;
        if (n == 4 && cp < 0x10000) return -1;
        if (cp >= 0xD800 && cp <= 0xDFFF) return -1;
        if (cp > 0x10FFFF) return -1;

        i += n;
        count++;
    }

    return count;
}

int main(void) {
    // Windows 控制台默认 GBK(936)，而源文件里的中文是 UTF-8，先切到 UTF-8 显示。
    SetConsoleOutputCP(CP_UTF8);

    int exit_code = 1;
    int global_ok = 0;
    CURL *curl = NULL;
    Buffer buf = {0};
    char errbuf[CURL_ERROR_SIZE] = {0};

    // 1. 初始化 libcurl（Windows 上会顺带初始化 Winsock 等）。
    CURLcode rc = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (rc != CURLE_OK) {
        fprintf(stderr, "出错: 初始化 libcurl 失败: %s\n", curl_easy_strerror(rc));
        goto cleanup;
    }
    global_ok = 1;

    curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "出错: 创建 libcurl easy 句柄失败\n");
        goto cleanup;
    }

    printf("正在请求: %s\n", API_URL);
    fflush(stdout);

    // 2. 配置请求：跟随重定向、总超时 15 秒、响应交给 write_callback。
    SETOPT(CURLOPT_URL, API_URL);
    SETOPT(CURLOPT_FOLLOWLOCATION, 1L);
    SETOPT(CURLOPT_TIMEOUT_MS, TIMEOUT_MS);
    SETOPT(CURLOPT_CONNECTTIMEOUT_MS, TIMEOUT_MS);
    SETOPT(CURLOPT_NOSIGNAL, 1L);
    SETOPT(CURLOPT_USERAGENT, "fetch_api_text/1.0");
    SETOPT(CURLOPT_WRITEFUNCTION, write_callback);
    SETOPT(CURLOPT_WRITEDATA, &buf);
    SETOPT(CURLOPT_ERRORBUFFER, errbuf);

    // 3. 发送请求并等响应全部读完。4xx/5xx 默认不算传输错误，后面用状态码判断。
    rc = curl_easy_perform(curl);
    if (rc != CURLE_OK) {
        if (buf.out_of_memory) {
            fprintf(stderr, "出错: 内存不足\n");
        } else if (errbuf[0] != '\0') {
            fprintf(stderr, "出错: 发送请求失败: %s\n", errbuf);
        } else {
            fprintf(stderr, "出错: 发送请求失败: %s\n", curl_easy_strerror(rc));
        }
        goto cleanup;
    }

    if (buf.out_of_memory) {
        fprintf(stderr, "出错: 内存不足\n");
        goto cleanup;
    }

    // 4. 取 HTTP 状态码，先打印再判断是否错误。
    long status = 0;
    rc = curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    if (rc != CURLE_OK) {
        fprintf(stderr, "出错: 读取状态码失败: %s\n", curl_easy_strerror(rc));
        goto cleanup;
    }

    printf("服务器返回状态码: %ld\n", status);
    fflush(stdout);

    if (status >= 400) {
        fprintf(stderr, "出错: 服务器返回错误状态码: %ld\n", status);
        goto cleanup;
    }

    // 5. 校验 UTF-8 并统计字符数。
    long long chars = utf8_count(buf.data, buf.len);
    if (chars < 0) {
        fprintf(stderr, "出错: 响应内容不是合法的 UTF-8 文本\n");
        goto cleanup;
    }

    printf("拉取成功，共 %lld 个字符。\n", chars);

    // 6. 以二进制方式写入文件（不把 \n 转成 \r\n），和其他版本逐字节一致。
    FILE *f = fopen(OUTPUT_PATH, "wb");
    if (!f) {
        fprintf(stderr, "出错: 打开文件失败 (errno=%d)\n", errno);
        goto cleanup;
    }

    if (fwrite(buf.data, 1, buf.len, f) != buf.len) {
        fprintf(stderr, "出错: 写入文件失败 (errno=%d)\n", errno);
        fclose(f);
        goto cleanup;
    }

    if (fclose(f) != 0) {
        fprintf(stderr, "出错: 关闭文件失败 (errno=%d)\n", errno);
        goto cleanup;
    }

    printf("已保存到: %s\n", OUTPUT_PATH);
    exit_code = 0;

cleanup:
    if (curl) curl_easy_cleanup(curl);
    if (global_ok) curl_global_cleanup();
    free(buf.data);
    return exit_code;
}
