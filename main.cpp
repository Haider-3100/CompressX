#include <iomanip>
#include <iostream>

#include "Archive.h"
#include "FileManager.h"
<<<<<<< HEAD
#include "Stats.h"
=======
#include "Huffman.h"
#include "LZ77.h"
#include "RLE.h"
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea

using namespace std;

void printUsage() {
    cout << "Usage:\n"
<<<<<<< HEAD
         << "  compressx c [-l 1|2|3] <method> <input file> <output file>\n"
         << "  compressx d <method> <input file> <output file>\n"
         << "  compressx a [-m <method>] [-l 1|2|3] <archive.cx> <files or folders...>\n"
=======
         << "  compressx c|d rle|huffman|lz77 <input file> <output file>\n"
         << "  compressx a [-m store|rle|huffman|lz77] <archive.cx> <files or folders...>\n"
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
         << "  compressx x <archive.cx> <output folder> [paths inside archive...]\n"
         << "  compressx l <archive.cx>\n"
         << "Methods: store, rle, huffman, lz77, hybrid, auto (archives use auto by default)\n"
         << "Levels: 1 = fast, 2 = normal (default), 3 = best\n";
}

// Reads "-m <method>" and "-l <level>" from argv[next] on, and moves
// 'next' past them. Returns false if one of them is wrong.
bool readOptions(int argc, char* argv[], int& next, Algorithm& algorithm, int& level) {
    while (next + 1 < argc) {
        string option = argv[next];
        string value = argv[next + 1];
        if (option == "-m") {
            if (!Compressor::fromName(value, algorithm)) {
                cout << "Unknown method: " << value << "\n";
                return false;
            }
        } else if (option == "-l") {
            if (value != "1" && value != "2" && value != "3") {
                cout << "Level must be 1, 2 or 3\n";
                return false;
            }
            level = stoi(value);
        } else {
            break;  // not an option, so the file names start here
        }
        next += 2;
    }
    return true;
}

// Files made with "c auto" start with 9 extra bytes, so "d auto" knows
// what to do: the algorithm id (1 byte) and the original size (8 bytes)
const size_t AUTO_HEADER = 9;

// "c" and "d": compress or decompress one file
int runSingleFile(int argc, char* argv[]) {
<<<<<<< HEAD
    string mode = argc > 1 ? argv[1] : "";
    int next = 2;
    Algorithm algorithm = Algorithm::Auto;
    int level = DEFAULT_LEVEL;
    if (!readOptions(argc, argv, next, algorithm, level)) {
        return 1;
    }
    if ((mode != "c" && mode != "d") || argc - next != 3 ||
        !Compressor::fromName(argv[next], algorithm)) {
=======
    string mode = argc == 5 ? argv[1] : "";
    string method = argc == 5 ? argv[2] : "";
    if ((mode != "c" && mode != "d") || (method != "rle" && method != "huffman" && method != "lz77")) {
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
        printUsage();
        return 1;
    }
    string inputPath = argv[next + 1];
    string outputPath = argv[next + 2];

    vector<Byte> data;
    if (!FileManager::readFile(inputPath, data)) {
        cout << "Could not read: " << inputPath << "\n";
        return 1;
    }

    FileStats stat;
    stat.name = inputPath;
    vector<Byte> result;
<<<<<<< HEAD

    if (mode == "c") {
        auto start = Stats::now();
        Algorithm used = algorithm;
        if (algorithm == Algorithm::Auto) {
            used = Compressor::compressBest(data, result, level);
        } else if (!Compressor::compress(algorithm, data, result, level)) {
=======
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
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
            cout << "File is too big for Huffman (4 GB or more)\n";
            return 1;
        }
        stat.compressMs = Stats::millisecondsSince(start);

        // Quick check: unpack it again to measure the decompression time
        vector<Byte> check;
        start = Stats::now();
        bool same = Compressor::decompress(used, result, data.size(), check) &&
                    check == data;
        stat.decompressMs = Stats::millisecondsSince(start);
        if (!same) {
            cout << "Check failed: the result does not unpack correctly\n";
            return 1;
        }

        if (algorithm == Algorithm::Auto) {
            vector<Byte> header;
            header.push_back(static_cast<Byte>(used));
            for (int i = 0; i < 8; i++) {
                header.push_back((data.size() >> (8 * i)) & 255);
            }
            result.insert(result.begin(), header.begin(), header.end());
        }
        stat.originalSize = data.size();
        stat.compressedSize = result.size();
        stat.algorithm = used;
    } else {
        Algorithm used = algorithm;
        bool good;
        auto start = Stats::now();
        if (algorithm == Algorithm::Auto) {
            // Read the 9 extra bytes "c auto" put at the front
            good = data.size() >= AUTO_HEADER && Compressor::isKnown(data[0]);
            if (good) {
                used = static_cast<Algorithm>(data[0]);
                uint64_t size = 0;
                for (int i = 0; i < 8; i++) {
                    size |= uint64_t(data[1 + i]) << (8 * i);
                }
                vector<Byte> packed(data.begin() + AUTO_HEADER, data.end());
                good = Compressor::decompress(used, packed, size, result);
            }
        } else {
            good = Compressor::decode(algorithm, data, result);
        }
        stat.decompressMs = Stats::millisecondsSince(start);
        if (!good) {
            cout << "Not a valid " << Compressor::name(algorithm)
                 << " file: " << inputPath << "\n";
            return 1;
        }
        stat.originalSize = result.size();
        stat.compressedSize = data.size();
        stat.algorithm = used;
    }

    if (!FileManager::writeFile(outputPath, result)) {
        cout << "Could not write: " << outputPath << "\n";
        return 1;
    }
    Stats::printTable({stat});
    return 0;
}

// "a": make an archive
int runAdd(int argc, char* argv[]) {
    int next = 2;
    Algorithm algorithm = Algorithm::Auto;  // the default since Week 7
    int level = DEFAULT_LEVEL;
    if (!readOptions(argc, argv, next, algorithm, level)) {
        return 1;
    }
    if (argc - next < 2) {  // need the archive and at least one input
        printUsage();
        return 1;
    }
    string archivePath = argv[next];
    vector<string> inputs(argv + next + 1, argv + argc);
    return Archive::create(archivePath, inputs, algorithm, level) ? 0 : 1;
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
