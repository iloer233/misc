@echo off
setlocal
cd /d "%~dp0"

uv sync
if errorlevel 1 exit /b 1

uv run pyinstaller --noconfirm --clean --onefile --console --name python_version --distpath .. --workpath build --specpath build main.py
if errorlevel 1 exit /b 1
echo Build OK: ..\python_version.exe
