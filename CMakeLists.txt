
cmake_minimum_required(VERSION 3.20)

project(SmartBank LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(SmartBank
    src/main.cpp
    src/Account.cpp
    src/Bank.cpp
    src/FileStorage.cpp
    src/Transaction.cpp
)

target_include_directories(SmartBank
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(SmartBank PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
