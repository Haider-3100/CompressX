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

# On Windows, use UTF-8 for file names (so names like résumé.txt work)
if(MINGW)
    enable_language(RC)
    target_sources(compressx PRIVATE windows/compressx.rc)
    # Put the g++ libraries inside the .exe, so it runs on any Windows PC
    target_link_options(compressx PRIVATE -static)
elseif(MSVC)
    target_sources(compressx PRIVATE windows/compressx.manifest)
endif()

# Older GCC (before 9) needs this extra library for std::filesystem
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    target_link_libraries(compressx PRIVATE stdc++fs)
endif()

# The window (Dear ImGui). Windows only for now: it uses the Win32 and
# OpenGL libraries that come with Windows. Without CMake: build_gui.bat
if(WIN32)
    file(GLOB IMGUI_SOURCES ${CMAKE_SOURCE_DIR}/third_party/imgui/*.cpp)
    add_executable(compressx_gui WIN32
        gui/gui_main.cpp
        gui/App.cpp
        gui/JobRunner.cpp
        gui/Screens.cpp
        gui/SelfTest.cpp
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
        ${IMGUI_SOURCES}
    )
    target_include_directories(compressx_gui PRIVATE include gui third_party/imgui)
    target_link_libraries(compressx_gui PRIVATE
        opengl32 gdi32 dwmapi imm32 ole32 uuid shell32)
    if(MINGW)
        target_sources(compressx_gui PRIVATE windows/compressx.rc)
        target_link_options(compressx_gui PRIVATE -static)
    elseif(MSVC)
        target_sources(compressx_gui PRIVATE windows/compressx.manifest)
        target_compile_options(compressx_gui PRIVATE /utf-8)
    endif()
endif()
