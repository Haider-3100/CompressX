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
<<<<<<< HEAD
    Hybrid = 4,   // Week 7: LZ77 first, then Huffman on the LZ77 output

    // Not a real algorithm: "try them all and keep the smallest".
    // It is never saved in an archive (the one that won is saved instead).
    Auto = 255
=======
    // Week 7 will add Hybrid = 4
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
};

// Compression levels (Week 7):
//   1 = fast    LZ77 checks 8 earlier spots,   auto tries rle, huffman, lz77
//   2 = normal  LZ77 checks 64 earlier spots,  auto also tries hybrid
//   3 = best    LZ77 checks 1024 earlier spots, auto also tries hybrid
const int DEFAULT_LEVEL = 2;

// Picks the right algorithm by its id, so the archive code does not
// need to know how each one works.
class Compressor {
public:
    // Returns false if the algorithm cannot handle this input
    static bool compress(Algorithm algorithm, const vector<Byte>& in,
                         vector<Byte>& out, int level = DEFAULT_LEVEL);

    // Auto mode: tries every algorithm allowed at 'level' and keeps the
    // smallest result. Returns the one it used. If nothing is smaller
    // than the original, the bytes are stored as they are.
    static Algorithm compressBest(const vector<Byte>& in, vector<Byte>& out,
                                  int level = DEFAULT_LEVEL);

    // Returns false if the data is damaged or does not give back
    // exactly 'originalSize' bytes
    static bool decompress(Algorithm algorithm, const vector<Byte>& in,
                           uint64_t originalSize, vector<Byte>& out);

    // Same, for when we do not know the original size (single files)
    static bool decode(Algorithm algorithm, const vector<Byte>& in,
                       vector<Byte>& out);

    // True if 'id' is one of the numbers saved in archives (0 to 4)
    static bool isKnown(uint8_t id);

<<<<<<< HEAD
    // "store", "rle", "huffman", "lz77", "hybrid", "auto" <-> Algorithm
=======
    // "store", "rle", "huffman", "lz77" <-> Algorithm
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
    static string name(Algorithm algorithm);
    static bool fromName(const string& name, Algorithm& algorithm);
};

#endif
