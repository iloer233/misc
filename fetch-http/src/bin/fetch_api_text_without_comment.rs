use std::error::Error;
use std::fs;
use std::time::Duration;

const API_URL: &str = "https://jsonplaceholder.typicode.com/posts/1";

const OUTPUT_PATH: &str = "output.txt";

const TIMEOUT_SECONDS: u64 = 15;

fn main() -> Result<(), Box<dyn Error>> {
    let client = reqwest::blocking::Client::builder()
        .timeout(Duration::from_secs(TIMEOUT_SECONDS))
        .build()?;

    println!("正在请求: {API_URL}");
    let response = client.get(API_URL).send()?;

    println!("服务器返回状态码: {}", response.status().as_u16());

    let response = response.error_for_status()?;
    let text = response.text()?;
    println!("拉取成功，共 {} 个字符。", text.chars().count());
    fs::write(OUTPUT_PATH, &text)?;
    println!("已保存到: {OUTPUT_PATH}");
    Ok(())
}
