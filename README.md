# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

<<<<<<< HEAD
Current progress: **Week 7 - Hybrid compression, auto-selection, levels and statistics**
=======
Current progress: **Week 6 - LZ77 (on top of the Week 5 archives)**
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea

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
build/compressx c -l 3 auto samples/example.txt samples/example.cmp
```

<<<<<<< HEAD
`c` compresses, `d` decompresses. Choose the method with `store`, `rle`,
`huffman`, `lz77`, `hybrid` or `auto` (use the same method to decompress as you
used to compress).
=======
`c` compresses, `d` decompresses. Choose the method with `rle`, `huffman` or `lz77`
(use the same method to decompress as you used to compress).
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea

### Archives (Week 5)

```
build/compressx a samples.cx samples                 # make an archive (auto)
build/compressx a -m rle backup.cx notes.txt photos   # pick the method
build/compressx a -m lz77 backup.cx notes.txt photos
build/compressx l samples.cx                         # list what is inside
build/compressx x samples.cx restored                # extract everything
build/compressx x samples.cx restored samples/example.txt   # extract one file
```

- `a` takes any mix of files and folders. Folders are added with everything
  inside them, including empty folders and empty files.
<<<<<<< HEAD
- `-m` is `store`, `rle`, `huffman`, `lz77`, `hybrid` or `auto` (default `auto`
  since Week 7). If a file would get bigger, it is stored as it is instead.
- `-l` is the level: `1` fast, `2` normal (default), `3` best.
=======
- `-m` is `store`, `rle`, `huffman` or `lz77` (default `huffman`). If a file would get
  bigger, it is stored as it is instead.
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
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

<<<<<<< HEAD
### Hybrid, auto, levels and statistics (Week 7)

- **Hybrid** (algorithm id 4): LZ77 first, then Huffman on the LZ77 output.
  Unpacking does it in reverse: Huffman first, then LZ77.
- **Auto** tries several algorithms on every file and keeps the smallest. If
  none of them is smaller than the original, the file is stored as it is.
  It is the default for archives. A file made with `c auto` starts with 9
  extra bytes (algorithm id + original size) so that `d auto` knows how to
  unpack it.
- **Levels** (`-l`):

  | Level | LZ77 spots checked per position | Auto tries |
  |---|---|---|
  | 1 fast | 8 | rle, huffman, lz77 |
  | 2 normal (default) | 64 | rle, huffman, lz77, hybrid |
  | 3 best | 1024 | rle, huffman, lz77, hybrid |

- **Statistics** are shown after `c`, `d`, `a` and `x`: original size,
  compressed size, % saved, compression ratio (original / compressed),
  compression time, decompression time and the algorithm, per file plus a
  total row. When compressing, every file is unpacked again right away to
  measure the decompression time (and to make sure it comes back exactly).
  Times use `std::chrono` and are in milliseconds. The code is in
  `include/Stats.h` and `src/Stats.cpp`.

```
    Original  Compressed   Saved     Ratio    Comp ms  Decomp ms  Method   File
      153064       74644   51.2%    2.05:1      14.66       4.30  hybrid   docs/app.exe
       20000           7  100.0% 2857.14:1       0.34       0.04  huffman  docs/blank.bin
       91893        8866   90.4%   10.36:1       3.14       0.45  hybrid   docs/notes.txt
       50000       50000    0.0%    1.00:1       3.60       0.00  store    docs/photo.jpg
      314957      133517   57.6%    2.36:1      21.74       4.80  TOTAL    (4 files)
```

Tests: `bash tests/lz77_roundtrip.sh build/compressx`,
`bash tests/archive_roundtrip.sh build/compressx` and
`bash tests/week7_roundtrip.sh build/compressx`.
=======
Tests: `bash tests/lz77_roundtrip.sh build/compressx` and
`bash tests/archive_roundtrip.sh build/compressx`.
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
