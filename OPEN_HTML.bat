@echo off
cd /d "%~dp0"
set "FILE=%~dp0compiler_report.html"
if not exist "%FILE%" (
    echo First run the compiler with --html:
    echo   out\build\x64-Debug\mcompiler.exe examples\valid\sample1.min --html
    pause
    exit /b 1
)
echo Opening in browser: %FILE%
start "" "%FILE%"
pause
