# folder-size

统计指定文件夹的总大小、文件/文件夹数量、最大的文件和文件类型统计。
Rust、Go、Python、C# 四个版本使用同一套输出格式与统计口径，仅用来对比语言的基本用法和写法差异。

## 用法

```powershell
cd D:\Documents\1\misc\folder-size
.\rust_version.exe D:\Games
.\go_version.exe D:\Games
.\python_version.exe D:\Games
.\csharp_version.exe D:\Games
```

四个 exe 都在本目录下。Python 版是 PyInstaller 打包的单文件 exe；C# 版是依赖 .NET 10 运行时的单文件 exe，安装相应运行时后可直接运行。

示例输出：

```text
Directory: D:\Games

Total size: 4.38 MB
Total files: 21
Total folders: 4

Largest files:
  1.  1.50 MB  alpha.bin
  2.  1.13 MB  beta.BIN
  3.  585.94 KB  pic.jpg
  4.  488.28 KB  archive.tar.gz
  5.  390.63 KB  photo.PNG

File types:
  .bin          2 files     2.63 MB
  .png          2 files   683.59 KB
  .jpg          1 files   585.94 KB
  .gz           1 files   488.28 KB
  .json         1 files     9.77 KB

Scan time: 0.00s
```

## 统计口径

- `Largest files`：按文件大小降序取前 5 个，大小相同按文件名的 Unicode 码点顺序升序；只显示文件名，不显示完整路径。
- `File types`：按扩展名分组，按总大小降序取前 5 种；总大小相同按文件数降序，再按扩展名升序。
- 扩展名取文件名最后一个 `.` 之后的部分并转 ASCII 小写；无扩展名归为 `(none)`（包括 `.gitignore` 这种只有开头一个点的名字）。
- 跳过符号链接和目录联接（junction）等重解析点，避免循环和重复统计；隐藏文件、系统文件照常统计。
- `Total folders` 只统计子文件夹，不含传入的根目录本身；`Total files` 只统计普通文件。
- 大小按 1024 进制换算：小于 1024 字节显示整数 `B`，更大的单位显示 `KB`/`MB`/`GB`/`TB`/`PB`/`EB`，保留两位小数并四舍五入（用整数运算，避免各语言浮点舍入差异）。
- `Scan time` 只统计扫描耗时，保留两位小数；这个值每次运行会不同，其余输出完全一致。
- 输出统一为 UTF-8、LF 换行。`Directory:` 原样显示传入的参数。
- 无参数或参数多于一个时输出 `Usage: folder_size <directory>` 到 stderr，退出码 1；路径不存在、不是文件夹或根目录无法读取时输出 `Error: ...` 到 stderr，退出码 1；子目录/条目读取失败时输出 `Warning: ...` 后继续统计。

## 目录与构建

每个版本按职责拆成同样的几部分：入口/参数检查、数据模型、目录扫描、大小格式化、报告输出。

| 版本   | 源码目录          | 构建脚本                   | 产物与说明                                                                           |
| ------ | ----------------- | -------------------------- | ------------------------------------------------------------------------------------ |
| Rust   | `rust_version/`   | `rust_version/build.bat`   | `rust_version.exe`，231,936 字节，无第三方依赖                                       |
| Go     | `go_version/`     | `go_version/build.bat`     | `go_version.exe`，2,950,656 字节，无第三方依赖                                       |
| Python | `python_version/` | `python_version/build.bat` | `python_version.exe`，9,970,459 字节，uv 管理 `.venv`，PyInstaller 6.22.3 单文件打包 |
| C#     | `csharp_version/` | `csharp_version/build.bat` | `csharp_version.exe`，181,786 字节，.NET 10 单文件（依赖已安装的 .NET 10 运行时）    |

构建脚本都是进入各自目录后执行即可，例如：

```powershell
cd python_version
.\build.bat
```

Python 版构建脚本实际执行的是 `uv sync` 和 `uv run pyinstaller --onefile ... main.py`；C# 版执行的是 `dotnet publish -c Release -r win-x64 --self-contained false -p:PublishSingleFile=true -o publish`。
