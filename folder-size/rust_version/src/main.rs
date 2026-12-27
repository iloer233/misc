mod format;
mod model;
mod report;
mod scanner;

use std::env;
use std::fs;
use std::path::Path;
use std::process::ExitCode;
use std::time::Instant;

fn main() -> ExitCode {
    enable_utf8_console();

    let args: Vec<String> = env::args().skip(1).collect();
    if args.len() != 1 {
        eprintln!("Usage: folder_size <directory>");
        return ExitCode::from(1);
    }
    let input = &args[0];
    let root = Path::new(input);

    // 先检查根目录本身：不存在、不是文件夹、无法访问分别报错。
    match fs::metadata(root) {
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => {
            eprintln!("Error: path does not exist: {input}");
            return ExitCode::from(1);
        }
        Err(_) => {
            eprintln!("Error: cannot access path: {input}");
            return ExitCode::from(1);
        }
        Ok(meta) if !meta.is_dir() => {
            eprintln!("Error: path is not a directory: {input}");
            return ExitCode::from(1);
        }
        Ok(_) => {}
    }

    let start = Instant::now();
    let result = match scanner::scan(root) {
        Ok(result) => result,
        Err(_) => {
            eprintln!("Error: cannot read directory: {input}");
            return ExitCode::from(1);
        }
    };
    let elapsed = start.elapsed().as_secs_f64();

    print!("{}", report::render(input, &result, elapsed));
    ExitCode::SUCCESS
}

// Windows 控制台默认 GBK，切到 UTF-8 方便显示中文路径/文件名。
#[cfg(windows)]
fn enable_utf8_console() {
    #[link(name = "kernel32")]
    unsafe extern "system" {
        fn SetConsoleOutputCP(code_page: u32) -> i32;
    }
    unsafe {
        SetConsoleOutputCP(65001);
    }
}

#[cfg(not(windows))]
fn enable_utf8_console() {}
