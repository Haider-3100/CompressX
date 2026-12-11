#include <iostream>

#include "FileManager.h"

using namespace std;

// Week 1 demo: read a file, write a copy, then check the copy is identical.
int main(int argc, char* argv[]) {
    if (argc != 3) {
        cout << "Usage: compressx <input file> <output file>\n";
        return 1;
    }
    string input = argv[1];
    string output = argv[2];

    vector<Byte> data;
    if (!FileManager::readFile(input, data)) {
        cout << "Could not read: " << input << "\n";
        return 1;
    }
    cout << "Read " << data.size() << " bytes\n";

    if (!FileManager::writeFile(output, data)) {
        cout << "Could not write: " << output << "\n";
        return 1;
    }
    cout << "Wrote " << FileManager::getFileSize(output) << " bytes\n";

    if (FileManager::compareFiles(input, output)) {
        cout << "Verified: files are identical\n";
        return 0;
    }
    cout << "ERROR: files are different\n";
    return 1;
}
