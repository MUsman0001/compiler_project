cmake_minimum_required(VERSION 3.14)
project(MiniCompiler VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(mcompiler
    src/main.cpp
    src/error.cpp
    src/token.cpp
    src/ast.cpp
    src/lexer.cpp
    src/first_follow.cpp
    src/parser.cpp
    src/symbol_table.cpp
    src/type_checker.cpp
    src/ir.cpp
    src/compile_pipeline.cpp
    src/visual_export.cpp
    src/html_report.cpp
)

target_include_directories(mcompiler PRIVATE include)

if(MSVC)
    target_compile_options(mcompiler PRIVATE /W3)
else()
    target_compile_options(mcompiler PRIVATE -Wall -Wextra -pedantic)
endif()
