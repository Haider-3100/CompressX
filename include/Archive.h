#ifndef ARCHIVE_H
#define ARCHIVE_H

#include <cstdint>
#include <string>
#include <vector>

#include "Compressor.h"

using namespace std;

// The .cx archive format (version 1). All numbers are little-endian
// (smallest byte first), the same way Huffman.cpp saves its numbers.
//
// Header:
//   4 bytes   magic "CMPX", so we know it is our file
//   1 byte    format version (1)
//   1 byte    flags (always 0 for now, kept for later versions)
//   4 bytes   number of entries
//
// Then for every entry (a file or a folder):
//   1 byte    type: 0 = file, 1 = folder
//   1 byte    algorithm id (see Compressor.h)
//   2 bytes   length of the path
//   n bytes   path inside the archive, UTF-8, folders split by '/'
//   8 bytes   original size
//   8 bytes   compressed size
//   4 bytes   CRC32 of the original bytes (always 0 until Week 8)
//   ...       the compressed bytes ('compressed size' of them)
//
// Folders are saved as their own entries, so empty folders come back too.

// What the archive says about one entry
struct ArchiveEntry {
    string path;
    bool isFolder;
    Algorithm algorithm;
    uint64_t originalSize;
    uint64_t compressedSize;
    uint32_t crc;         // not checked yet (Week 8)
    uint64_t dataOffset;  // where its bytes start in the archive file
};

class Archive {
public:
    // Puts files and folders (with everything inside them) into a new
    // archive. Every file uses 'algorithm', unless that makes it bigger,
    // then it is stored as it is.
    static bool create(const string& archivePath, const vector<string>& inputs,
                       Algorithm algorithm);

    // Reads and checks every entry header, without unpacking anything
    static bool list(const string& archivePath, vector<ArchiveEntry>& entries);

    // Unpacks into 'outputFolder'. If 'only' is not empty, just those
    // paths (a folder name takes everything inside it).
    static bool extract(const string& archivePath, const string& outputFolder,
                        const vector<string>& only);

    // False for paths that could write outside the output folder:
    // absolute paths, "..", "\", drive letters like "C:", empty parts
    static bool isSafePath(const string& path);
};

#endif
