#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "Compressor.h"
#include "Stats.h"

using namespace std;

// The .cx archive format (version 1). Numbers are saved smallest byte
// first, the same way Huffman.cpp saves its numbers.
//
// Header:
//   4 bytes   "CMPX", so we know it is our file
//   1 byte    version (1)
//   1 byte    flags (always 0 for now)
//   4 bytes   number of entries
//
// Then for every entry (a file or a folder):
//   1 byte    type: 0 = file, 1 = folder
//   1 byte    algorithm id (see Compressor.h)
//   2 bytes   length of the path
//   n bytes   path inside the archive, folders split by '/'
//   8 bytes   original size
//   8 bytes   compressed size
//   4 bytes   CRC32 of the original bytes (Week 8). 0 means "no checksum":
//             archives made before Week 8 always have 0 here.
//   ...       the compressed bytes
//
// Folders are their own entries, so empty folders are kept too.

// What the archive says about one entry
struct ArchiveEntry {
    string path;
    bool isFolder;
    Algorithm algorithm;
    uint64_t originalSize;
    uint64_t compressedSize;
    size_t dataStart;  // where its bytes start in the archive file
    uint32_t crc;      // CRC32 of the original bytes, 0 = none saved
    string check;      // after list(): "ok", "BAD", "none" (no CRC) or "-" (folder)
};

// Extra information for a program with a window (the GUI). The functions
// below take an optional pointer to one. The command line leaves it out
// and gets its table printed, the GUI gets the numbers in 'stats' instead.
struct ArchiveReport {
    vector<FileStats> stats;
    // Called before every entry. Return false to cancel the work.
    function<bool(size_t done, size_t total, const string& name)> progress;
};

class Archive {
public:
    // Puts files and folders (with everything inside them) into a new
    // archive. A file that would get bigger is stored as it is.
    // Algorithm::Auto picks the smallest algorithm for every file.
    // Prints a statistics table at the end.
    static bool create(const string& archivePath, const vector<string>& inputs,
                       Algorithm algorithm, int level = DEFAULT_LEVEL,
                       ArchiveReport* report = nullptr);

    // Reads the archive and unpacks every file in memory (nothing is
    // written) to compare it with its saved CRC32. The result is in
    // 'check' of every entry. Returns false only if the archive cannot be
    // read; a file with a wrong CRC is marked "BAD".
    static bool list(const string& archivePath, vector<ArchiveEntry>& entries,
                     ArchiveReport* report = nullptr);

    // Unpacks into 'outputFolder'. If 'only' is not empty, just those
    // paths (a folder name takes everything inside it). Prints a
    // statistics table with the time each file took to unpack.
    // A file whose CRC32 does not match is NOT written: it is reported by
    // name and skipped, the other files are still unpacked, and the
    // result is false.
    static bool extract(const string& archivePath, const string& outputFolder,
                        const vector<string>& only,
                        ArchiveReport* report = nullptr);

    // False for paths that could write outside the output folder:
    // starting with "/", containing "\" or ":", or with an empty, "." or
    // ".." part
    static bool isSafePath(const string& path);
};

#endif
