cmake_minimum_required(VERSION 3.16)
project(binary_string_table CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# CSV → .bin 변환 툴
add_executable(tablegen tools/tablegen.cpp)

# 런타임 사용 데모
add_executable(demo
    examples/demo.cpp
    src/StringTable.cpp
    src/LocalizationManager.cpp)
