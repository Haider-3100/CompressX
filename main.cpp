#include <iostream>

#include "FileManager.h"
#include "RLE.h"

using namespace std;

int main(int argc, char* argv[]) {
    // "c" compresses, "d" decompresses
    string mode = argc == 4 ? argv[1] : "";
    if (mode != "c" && mode != "d") {
        cout << "Usage: compressx c|d <input file> <output file>\n";
        return 1;
    }

    vector<Byte> data;
    if (!FileManager::readFile(argv[2], data)) {
        cout << "Could not read: " << argv[2] << "\n";
        return 1;
    }

    vector<Byte> result = mode == "c" ? compress(data) : decompress(data);

    if (!FileManager::writeFile(argv[3], result)) {
        cout << "Could not write: " << argv[3] << "\n";
        return 1;
    }
    cout << data.size() << " bytes -> " << result.size() << " bytes\n";
    return 0;
}