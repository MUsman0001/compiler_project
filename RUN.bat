@echo off
cd /d "%~dp0"
echo Looking for mcompiler.exe...

set "EXE="
if exist "out\build\x64-Debug\mcompiler.exe" set "EXE=out\build\x64-Debug\mcompiler.exe"
if exist "out\build\x64-Release\mcompiler.exe" set "EXE=out\build\x64-Release\mcompiler.exe"
if exist "build\Debug\mcompiler.exe" set "EXE=build\Debug\mcompiler.exe"
if exist "build\Release\mcompiler.exe" set "EXE=build\Release\mcompiler.exe"
if exist "build\mcompiler.exe" set "EXE=build\mcompiler.exe"

if "%EXE%"=="" (
    echo.
    echo NOT FOUND. Build in Visual Studio first:
    echo   1. Open folder d:\compiler
    echo   2. Build - Build All
    echo   3. Run this file again
    echo.
    pause
    exit /b 1
)

echo Running: %EXE%
echo.
"%EXE%" examples\valid\sample1.min --all
echo.
pause
