#include <iostream>

#include "FileManager.h"
#include "Huffman.h"
#include "RLE.h"

using namespace std;

int main(int argc, char* argv[]) {
    // "c" compresses, "d" decompresses
    string mode = argc == 5 ? argv[1] : "";
    string method = argc == 5 ? argv[2] : "";
    if ((mode != "c" && mode != "d") || (method != "rle" && method != "huffman")) {
        cout << "Usage: compressx c|d rle|huffman <input file> <output file>\n";
        return 1;
    }
    string inputPath = argv[3];
    string outputPath = argv[4];

    vector<Byte> data;
    if (!FileManager::readFile(inputPath, data)) {
        cout << "Could not read: " << inputPath << "\n";
        return 1;
    }

    vector<Byte> result;
    if (method == "rle") {
        result = mode == "c" ? compress(data) : decompress(data);
    } else if (mode == "c") {
        if (!Huffman::compress(data, result)) {
            cout << "File is too big for Huffman (4 GB or more)\n";
            return 1;
        }
    } else if (!Huffman::decompress(data, result)) {
        cout << "Not a valid Huffman file: " << inputPath << "\n";
        return 1;
    }

    if (!FileManager::writeFile(outputPath, result)) {
        cout << "Could not write: " << outputPath << "\n";
        return 1;
    }
    cout << data.size() << " bytes -> " << result.size() << " bytes\n";
    return 0;
}