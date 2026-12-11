#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>

using namespace std;

// One byte of a file (0 to 255)
using Byte = unsigned char;

class FileManager {
public:
    // Size of a file in bytes. Returns -1 if the file cannot be opened.
    static long long getFileSize(const string& path);

    // Read a whole file into 'data', chunk by chunk. Returns false on failure.
    static bool readFile(const string& path, vector<Byte>& data,
                         size_t chunkSize = 4096);

    // Write 'data' to a file (replaces it if it exists). Returns false on failure.
    static bool writeFile(const string& path, const vector<Byte>& data);

    // True if both files exist and have exactly the same bytes.
    static bool compareFiles(const string& file1, const string& file2);
};

#endif
