# CompressX

A C++ file compression tool (custom `.cx` format), built from scratch.

Current progress: **Week 8 (CRC32 only) - integrity checks on top of Week 7**

## Build

```
cmake -S . -B build
cmake --build build
```

## The window (GUI, Windows)

```
.\build_gui.bat                  # needs only g++ from MSYS2, no CMake
.\build\compressx_gui.exe
```

- **Compress** tab: drop files or folders on the window (or use the buttons, or
  paste a path), choose the method and level, and press Compress. The same
  statistics as on the command line are shown in a table.
- **Extract** tab: drop a `.cx` file on the window to see what is inside and
  if the CRC32 of every file is ok. Extract everything or only the ticked files.
- The work runs on a second thread, so the window does not freeze. Cancel stops
  before the next file.
- `build\compressx_gui.exe --selftest <new folder>` compresses and extracts test
  files with the same functions the buttons use and compares every byte. It has
  no console, so in PowerShell add `| Out-Host` to see the text.

The code is in `gui/`: `gui_main.cpp` (the window), `Screens.cpp` (what is
drawn), `App.cpp` (what the buttons do), `JobRunner.cpp` (the second thread).
Dear ImGui 1.93.1 (MIT license) is in `third_party/imgui`.

## Run

### One file (Weeks 1-4)

```
build/compressx c huffman samples/example.txt samples/example.huf
build/compressx d huffman samples/example.huf samples/copy.txt
build/compressx c -l 3 auto samples/example.txt samples/example.cmp
```

`c` compresses, `d` decompresses. Choose the method with `store`, `rle`,
`huffman`, `lz77`, `hybrid` or `auto` (use the same method to decompress as you
used to compress).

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
- `-m` is `store`, `rle`, `huffman`, `lz77`, `hybrid` or `auto` (default `auto`
  since Week 7). If a file would get bigger, it is stored as it is instead.
- `-l` is the level: `1` fast, `2` normal (default), `3` best.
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

### CRC32 integrity check (Week 8)

Only CRC32 was done from Week 8 (no chunked large files, no benchmarks).
The code is in `include/CRC32.h` and `src/CRC32.cpp` (a 256-entry table,
one lookup per byte; the CRC32 of `123456789` is `cbf43926`).

- `a` saves the CRC32 of every file's **original** bytes in its entry.
- `x` unpacks each file and checks its CRC32 before writing it. A file that
  does not match is **not written**: its name is printed
  (`CRC32 check FAILED, not written: ...`), the other files are still
  extracted, and the program exits with 1.
- `l` now unpacks every file in memory (nothing is written) and shows the
  saved CRC32 and the result: `ok`, `BAD` or `none`. It exits with 1 if any
  file is `BAD`.
- Archives made before Week 8 have 0 as their CRC. 0 is treated as "no
  checksum", so these archives still work; their files show `none`.

```
    Original      Packed   Saved  Method   CRC32     Check  Path
          50           2   96.0%  rle      47d7ba7d  ok     a.txt
           -           -       -  folder   -         -      dir/
```

Tests: `bash tests/lz77_roundtrip.sh build/compressx`,
`bash tests/archive_roundtrip.sh build/compressx`,
`bash tests/week7_roundtrip.sh build/compressx` and
`bash tests/crc32_test.sh build/compressx`.
