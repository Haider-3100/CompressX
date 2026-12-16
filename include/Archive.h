#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <cstdint>
#include <string>
#include <vector>

#include "Compressor.h"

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
//   4 bytes   CRC32 of the original bytes (always 0 until Week 8)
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
};

class Archive {
public:
    // Puts files and folders (with everything inside them) into a new
    // archive. A file that would get bigger is stored as it is.
    // Algorithm::Auto picks the smallest algorithm for every file.
    // Prints a statistics table at the end.
    static bool create(const string& archivePath, const vector<string>& inputs,
                       Algorithm algorithm, int level = DEFAULT_LEVEL);

    // Reads and checks the archive without unpacking anything
    static bool list(const string& archivePath, vector<ArchiveEntry>& entries);

    // Unpacks into 'outputFolder'. If 'only' is not empty, just those
    // paths (a folder name takes everything inside it). Prints a
    // statistics table with the time each file took to unpack.
    static bool extract(const string& archivePath, const string& outputFolder,
                        const vector<string>& only);

    // False for paths that could write outside the output folder:
    // starting with "/", containing "\" or ":", or with an empty, "." or
    // ".." part
    static bool isSafePath(const string& path);
};

#endif
