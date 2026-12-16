# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

Current progress: **Week 6 - LZ77 (on top of the Week 5 archives)**

## Build

```
cmake -S . -B build
cmake --build build
```

## Run

### One file (Weeks 1-4)

```
build/compressx c huffman samples/example.txt samples/example.huf
build/compressx d huffman samples/example.huf samples/copy.txt
```

`c` compresses, `d` decompresses. Choose the method with `rle`, `huffman` or `lz77`
(use the same method to decompress as you used to compress).

### Archives (Week 5)

```
build/compressx a samples.cx samples                 # make an archive
build/compressx a -m rle backup.cx notes.txt photos   # pick the method
build/compressx a -m lz77 backup.cx notes.txt photos
build/compressx l samples.cx                         # list what is inside
build/compressx x samples.cx restored                # extract everything
build/compressx x samples.cx restored samples/example.txt   # extract one file
```

- `a` takes any mix of files and folders. Folders are added with everything
  inside them, including empty folders and empty files.
- `-m` is `store`, `rle`, `huffman` or `lz77` (default `huffman`). If a file would get
  bigger, it is stored as it is instead.
- `x` puts everything under the output folder, keeping the folder structure.
  You can name files or folders to extract only those.
- Paths that could escape the output folder (`..`, absolute paths, `C:`) are
  rejected, and a damaged or cut-off archive gives an error instead of crashing.

The archive layout is described at the top of `include/Archive.h`.

On Windows use `.\build\compressx.exe` (or `.\build\Debug\compressx.exe` with MSVC).

### LZ77 (Week 6)

LZ77 replaces repeated data with "go back N bytes and copy M bytes". The code
is in `include/LZ77.h` and `src/LZ77.cpp`.

- Window: the last 32 KB. Matches are 3 to 258 bytes long.
- To find matches fast, earlier positions are grouped by their first 3 bytes
  (a hash chain), and at most 64 of them are checked per position.
- A match may overlap itself, so `abcabcabc` is `abc` plus one copy of 6 bytes.
- Compressed data is a flag byte followed by up to 8 tokens (a literal byte or
  a 3-byte offset/length reference). The exact layout is in `LZ77.h`.
- Very random data gets a bit bigger (about 1/8 extra). Archives avoid this by
  storing the file as it is when the result is not smaller.

Tests: `bash tests/lz77_roundtrip.sh build/compressx` and
`bash tests/archive_roundtrip.sh build/compressx`.
