@echo off
cd /d "%~dp0"
set "FILE=%~dp0compiler_report.html"
if not exist "%FILE%" goto nofile
where msedge >nul 2>&1 && (start msedge "%FILE%" & goto done)
where chrome >nul 2>&1 && (start chrome "%FILE%" & goto done)
rundll32 url.dll,FileProtocolHandler "%FILE%"
:done
exit /b 0
:nofile
echo Run: mcompiler.exe examples\valid\sample1.min --html
pause
