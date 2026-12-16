# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

Current progress: **Week 5 - .cx archives (multiple files and folders)**

## Build

```
cmake -S . -B build
cmake --build build
```sdks

## Run

### One file (Weeks 1-4)

```
build/compressx c huffman samples/example.txt samples/example.huf
build/compressx d huffman samples/example.huf samples/copy.txt
```

`c` compresses, `d` decompresses. Choose the method with `rle` or `huffman`
(use the same method to decompress as you used to compress).

### Archives (Week 5)

```
build/compressx a samples.cx samples                 # make an archive
build/compressx a -m rle backup.cx notes.txt photos   # pick the method
build/compressx l samples.cx                         # list what is inside
build/compressx x samples.cx restored                # extract everything
build/compressx x samples.cx restored samples/example.txt   # extract one file
```

- `a` takes any mix of files and folders. Folders are added with everything
  inside them, including empty folders and empty files.
- `-m` is `store`, `rle` or `huffman` (default `huffman`). If a file would get
  bigger, it is stored as it is instead.
- `x` puts everything under the output folder, keeping the folder structure.
  You can name files or folders to extract only those.
- Paths that could escape the output folder (`..`, absolute paths, `C:`) are
  rejected, and a damaged or cut-off archive gives an error instead of crashing.

The archive layout is described at the top of `include/Archive.h`.

On Windows use `.\build\compressx.exe` (or `.\build\Debug\compressx.exe` with MSVC).
