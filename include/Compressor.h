#ifndef COMPRESSOR_H
#define COMPRESSOR_H

#include <cstdint>
#include <string>
#include <vector>

#include "FileManager.h"  // for Byte

using namespace std;

// Every algorithm has a number. This number is saved in the archive,
// so never change the existing ones, only add new ones at the end.
enum class Algorithm : uint8_t {
    Stored = 0,   // not compressed, the bytes are kept as they are
    RLE = 1,
    Huffman = 2,
    LZ77 = 3,     // Week 6
    // Week 7 will add Hybrid = 4
};

// Picks the right algorithm by its id, so the archive code does not
// need to know how each one works.
class Compressor {
public:
    // Returns false if the algorithm cannot handle this input
    static bool compress(Algorithm algorithm, const vector<Byte>& in,
                         vector<Byte>& out);

    // Returns false if the data is damaged or does not give back
    // exactly 'originalSize' bytes
    static bool decompress(Algorithm algorithm, const vector<Byte>& in,
                           uint64_t originalSize, vector<Byte>& out);

    // True if 'id' is one of the numbers above
    static bool isKnown(uint8_t id);

    // "store", "rle", "huffman", "lz77" <-> Algorithm
    static string name(Algorithm algorithm);
    static bool fromName(const string& name, Algorithm& algorithm);
};

#endif
