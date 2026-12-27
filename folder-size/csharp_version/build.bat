@echo off
setlocal
cd /d "%~dp0"

dotnet publish -c Release -r win-x64 --self-contained false -p:PublishSingleFile=true -p:DebugType=None -p:DebugSymbols=false -o publish
if errorlevel 1 exit /b 1
copy /Y publish\csharp_version.exe ..\csharp_version.exe >nul
if errorlevel 1 exit /b 1
echo Build OK: ..\csharp_version.exe
