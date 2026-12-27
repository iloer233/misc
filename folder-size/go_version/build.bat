@echo off
setlocal
cd /d "%~dp0"

go build -o ..\go_version.exe .
if errorlevel 1 exit /b 1
echo Build OK: ..\go_version.exe
