cmake_minimum_required(VERSION 3.16)
project(CompressX CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(compressx
    main.cpp
    src/FileManager.cpp
    src/Huffman.cpp
    src/LZ77.cpp
    src/RLE.cpp
    src/BitReader.cpp
    src/BitWriter.cpp
    src/Compressor.cpp
    src/Archive.cpp
    src/Stats.cpp
    src/CRC32.cpp
)

target_include_directories(compressx PRIVATE include)

# Older GCC (before 9) needs this extra library for std::filesystem
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    target_link_libraries(compressx PRIVATE stdc++fs)
endif()
