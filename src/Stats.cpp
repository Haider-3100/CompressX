#include "Stats.h"

#include <iomanip>
#include <iostream>
#include <sstream>

chrono::steady_clock::time_point Stats::now() {
    return chrono::steady_clock::now();
}

double Stats::millisecondsSince(chrono::steady_clock::time_point start) {
    chrono::duration<double, milli> passed = chrono::steady_clock::now() - start;
    return passed.count();
}

// A number with 'digits' digits after the point, or "-" if it is negative
static string number(double value, int digits) {
    if (value < 0) {
        return "-";
    }
    ostringstream text;
    text << fixed << setprecision(digits) << value;
    return text.str();
}

// Prints one line of the table
static void printRow(const string& name, uint64_t original, uint64_t compressed,
                     const string& method, double compressMs, double decompressMs) {
    // Percentage of space saved: negative if the file got bigger
    double saved = 0;
    if (original != 0) {
        saved = 100.0 * (1.0 - double(compressed) / original);
    }
    ostringstream savedText;
    savedText << fixed << setprecision(1) << saved << "%";

    // Compression ratio: original size / compressed size, like 3.50:1
    string ratio = compressed == 0 ? "-" :
        number(double(original) / compressed, 2) + ":1";

    cout << setw(12) << original << setw(12) << compressed << setw(8) << savedText.str()
         << setw(10) << ratio << setw(11) << number(compressMs, 2) << setw(11)
         << number(decompressMs, 2) << "  " << left << setw(9) << method << right
         << name << "\n";
}

void Stats::printTable(const vector<FileStats>& files) {
    cout << setw(12) << "Original" << setw(12) << "Compressed" << setw(8) << "Saved"
         << setw(10) << "Ratio" << setw(11) << "Comp ms" << setw(11) << "Decomp ms"
         << "  " << left << setw(9) << "Method" << right << "File\n";

    uint64_t totalOriginal = 0, totalCompressed = 0;
    double totalCompress = 0, totalDecompress = 0;
    for (const FileStats& file : files) {
        printRow(file.name, file.originalSize, file.compressedSize,
                 Compressor::name(file.algorithm), file.compressMs, file.decompressMs);
        totalOriginal += file.originalSize;
        totalCompressed += file.compressedSize;
        totalCompress += file.compressMs;
        totalDecompress += file.decompressMs;
    }

    if (files.size() > 1) {
        // A total time is only shown if every file was timed
        bool timedCompress = true, timedDecompress = true;
        for (const FileStats& file : files) {
            timedCompress = timedCompress && file.compressMs >= 0;
            timedDecompress = timedDecompress && file.decompressMs >= 0;
        }
        printRow("(" + to_string(files.size()) + " files)", totalOriginal,
                 totalCompressed, "TOTAL", timedCompress ? totalCompress : -1,
                 timedDecompress ? totalDecompress : -1);
    }
}
