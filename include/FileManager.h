#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <filesystem>
#include <string>
#include <vector>

using namespace std;

// Paths are filesystem::path, so a plain string still works, and the
// archive code can pass folder paths with non-English names too.

// One byte of a file (0 to 255)
using Byte = unsigned char;

class FileManager {
public:
    // Size of a file in bytes. Returns -1 if the file cannot be opened.
    static long long getFileSize(const filesystem::path& path);

    // Read a whole file into 'data', chunk by chunk. Returns false on failure.
    static bool readFile(const filesystem::path& path, vector<Byte>& data,
                         size_t chunkSize = 4096);

    // Write 'data' to a file (replaces it if it exists). Returns false on failure.
    static bool writeFile(const filesystem::path& path, const vector<Byte>& data);

    // True if both files exist and have exactly the same bytes.
    static bool compareFiles(const filesystem::path& file1,
                             const filesystem::path& file2);
};

#endif
