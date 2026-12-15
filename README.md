# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

Current progress: **Week 1 - Binary File Manager**

## Build

```
cmake -S . -B build
cmake --build build
```sdks

## Run

```
build/compressx c huffman samples/example.txt samples/example.cx
build/compressx d huffman samples/example.cx samples/copy.txt
```

`c` compresses, `d` decompresses. Choose the method with `rle` or `huffman`
(use the same method to decompress as you used to compress).

On Windows use `.\build\compressx.exe` (or `.\build\Debug\compressx.exe` with MSVC).
