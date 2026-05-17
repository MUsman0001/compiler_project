@echo off
set CXX=g++
where g++ >nul 2>&1 || set CXX=clang++

if not exist build mkdir build

%CXX% -std=c++17 -Wall -Wextra -Iinclude ^
  src/main.cpp src/error.cpp src/token.cpp src/ast.cpp src/lexer.cpp ^
  src/first_follow.cpp src/parser.cpp src/symbol_table.cpp ^
  src/type_checker.cpp src/ir.cpp ^
  -o build/mcompiler.exe

if errorlevel 1 exit /b 1
echo Built build\mcompiler.exe
