#include "FileManager.h"

#include <fstream>

using namespace std;

long long FileManager::getFileSize(const filesystem::path& path) {
    // Open at the end of the file ("ate"), so the position equals the size
    ifstream file(path, ios::binary | ios::ate);
    if (!file) {
        return -1;
    }
    return static_cast<long long>(file.tellg());
}

bool FileManager::readFile(const filesystem::path& path, vector<Byte>& data,
                           size_t chunkSize) {
    ifstream file(path, ios::binary);
    if (!file || chunkSize == 0) {
        return false;
    }

    data.clear();
    vector<Byte> buffer(chunkSize);

    while (file) {
        file.read(reinterpret_cast<char*>(buffer.data()), chunkSize);
        size_t got = file.gcount();  // the last chunk may be smaller
        data.insert(data.end(), buffer.begin(), buffer.begin() + got);
    }
    return true;
}

bool FileManager::writeFile(const filesystem::path& path, const vector<Byte>& data) {
    ofstream file(path, ios::binary);
    if (!file) {
        return false;
    }
    if (!data.empty()) {
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
    }
    return static_cast<bool>(file);
}

bool FileManager::compareFiles(const filesystem::path& file1,
                               const filesystem::path& file2) {
    vector<Byte> a, b;
    if (!readFile(file1, a) || !readFile(file2, b)) {
        return false;
    }
    return a == b;  // same length and same bytes
}
