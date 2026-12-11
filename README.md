# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

Current progress: **Week 1 - Binary File Manager**

## Build

```
cmake -S . -B build
cmake --build build
```

## Run

```
build/compressx samples/example.txt samples/copy.txt
```

On Windows use `.\build\compressx.exe` (or `.\build\Debug\compressx.exe` with MSVC).
