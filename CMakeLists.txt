cmake_minimum_required(VERSION 3.16)
project(CompressX CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(compressx
    main.cpp
    src/FileManager.cpp
    src/Huffman.cpp
    src/BitReader.cpp
    src/BitWriter.cpp
)

target_include_directories(compressx PRIVATE include)
