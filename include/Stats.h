#ifndef STATS_H
#define STATS_H

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "Compressor.h"

using namespace std;

// The numbers we show for one file (Week 7)
struct FileStats {
    string name;
    uint64_t originalSize = 0;
    uint64_t compressedSize = 0;
    Algorithm algorithm = Algorithm::Stored;
    double compressMs = -1;    // -1 means "not measured", shown as "-"
    double decompressMs = -1;
};

class Stats {
public:
    // Start a stopwatch with now(), read it with millisecondsSince()
    static chrono::steady_clock::time_point now();
    static double millisecondsSince(chrono::steady_clock::time_point start);

    // Prints one row per file and, if there is more than one, a total row:
    // original size, compressed size, % saved, ratio, times and algorithm
    static void printTable(const vector<FileStats>& files);
};

#endif
