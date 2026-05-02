cmake_minimum_required(VERSION 3.16)
project(tinyc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(tinyc
    src/main.cpp
    src/lexer.cpp
    src/parser.cpp
    src/semantic.cpp
    src/codegen_c.cpp
)

target_include_directories(tinyc PRIVATE include)

if (MSVC)
    target_compile_options(tinyc PRIVATE /W4 /permissive-)
else()
    target_compile_options(tinyc PRIVATE -Wall -Wextra -Wpedantic)
endif()
