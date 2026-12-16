#include <iomanip>
#include <iostream>

#include "Archive.h"
#include "FileManager.h"
#include "Huffman.h"
#include "LZ77.h"
#include "RLE.h"

using namespace std;

void printUsage() {
    cout << "Usage:\n"
         << "  compressx c|d rle|huffman|lz77 <input file> <output file>\n"
         << "  compressx a [-m store|rle|huffman|lz77] <archive.cx> <files or folders...>\n"
         << "  compressx x <archive.cx> <output folder> [paths inside archive...]\n"
         << "  compressx l <archive.cx>\n";
}

// "c" and "d": compress or decompress one file (Weeks 1 to 4)
int runSingleFile(int argc, char* argv[]) {
    string mode = argc == 5 ? argv[1] : "";
    string method = argc == 5 ? argv[2] : "";
    if ((mode != "c" && mode != "d") || (method != "rle" && method != "huffman" && method != "lz77")) {
        printUsage();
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
    } else if (method == "lz77") {
        if (mode == "c") {
            LZ77::compress(data, result);
        } else if (!LZ77::decompress(data, result)) {
            cout << "Not a valid LZ77 file: " << inputPath << "\n";
            return 1;
        }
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

// "a": make an archive
int runAdd(int argc, char* argv[]) {
    int next = 2;
    Algorithm algorithm = Algorithm::Huffman;  // the default
    if (argc > 3 && string(argv[2]) == "-m") {
        if (!Compressor::fromName(argv[3], algorithm)) {
            cout << "Unknown method: " << argv[3] << "\n";
            return 1;
        }
        next = 4;
    }
    if (argc - next < 2) {  // need the archive and at least one input
        printUsage();
        return 1;
    }
    string archivePath = argv[next];
    vector<string> inputs(argv + next + 1, argv + argc);
    return Archive::create(archivePath, inputs, algorithm) ? 0 : 1;
}

// "l": show what is in an archive
int runList(const string& archivePath) {
    vector<ArchiveEntry> entries;
    if (!Archive::list(archivePath, entries)) {
        return 1;
    }
    uint64_t totalOriginal = 0, totalCompressed = 0;
    int files = 0, folders = 0;
    cout << setw(12) << "Original" << setw(12) << "Packed" << setw(8) << "Saved"
         << "  Method   Path\n";
    for (const ArchiveEntry& entry : entries) {
        if (entry.isFolder) {
            cout << setw(12) << "-" << setw(12) << "-" << setw(8) << "-"
                 << "  " << left << setw(9) << "folder" << right << entry.path
                 << "/\n";
            folders++;
            continue;
        }
        // Percentage of space saved (0 for an empty file)
        double saved = entry.originalSize == 0 ? 0 :
            100.0 * (1.0 - double(entry.compressedSize) / entry.originalSize);
        cout << setw(12) << entry.originalSize << setw(12) << entry.compressedSize
             << setw(7) << fixed << setprecision(1) << saved << "%  " << left
             << setw(9) << Compressor::name(entry.algorithm) << right << entry.path
             << "\n";
        totalOriginal += entry.originalSize;
        totalCompressed += entry.compressedSize;
        files++;
    }
    cout << files << " files, " << folders << " folders, " << totalOriginal
         << " bytes -> " << totalCompressed << " bytes\n";
    return 0;
}

int main(int argc, char* argv[]) {
    string command = argc > 1 ? argv[1] : "";

    if (command == "a") {
        return runAdd(argc, argv);
    }
    if (command == "x" && argc >= 4) {
        vector<string> only(argv + 4, argv + argc);
        return Archive::extract(argv[2], argv[3], only) ? 0 : 1;
    }
    if (command == "l" && argc == 3) {
        return runList(argv[2]);
    }
    return runSingleFile(argc, argv);
}
