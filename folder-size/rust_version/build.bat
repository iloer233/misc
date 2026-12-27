@echo off
setlocal
cd /d "%~dp0"

cargo build --release
if errorlevel 1 exit /b 1
copy /Y target\release\folder_size.exe ..\rust_version.exe >nul
if errorlevel 1 exit /b 1
echo Build OK: ..\rust_version.exe
