@echo off
cd /d "%~dp0"
set "EXE="
if exist "out\build\x64-Debug\mcompiler.exe" set "EXE=out\build\x64-Debug\mcompiler.exe"
if exist "out\build\x64-Release\mcompiler.exe" set "EXE=out\build\x64-Release\mcompiler.exe"
if exist "build\mcompiler.exe" set "EXE=build\mcompiler.exe"

if "%EXE%"=="" (
    echo Build the project in Visual Studio first.
    pause
    exit /b 1
)

if exist "user_input.min" (
    echo Compiling user_input.min ...
    "%EXE%" user_input.min --html compiler_report.html
) else (
    echo Compiling sample1.min ...
    "%EXE%" examples\valid\sample1.min --html compiler_report.html
)

if exist "compiler_report.html" (
    echo Opening report in browser...
    start "" "%~dp0compiler_report.html"
) else (
    echo Report not created.
)
pause
