#ifndef LZ77_H
#define LZ77_H

#include <vector>

#include "FileManager.h"  // for Byte

using namespace std;

// LZ77: for every position, look back through the last WINDOW_SIZE bytes
// for the longest earlier copy of what comes next. If that copy is at
// least MIN_MATCH bytes long, write "go back 'offset' bytes and copy
// 'length' bytes" instead of the bytes themselves.
//
// What a compressed file contains:
//   8 bytes    original size
//   the rest   groups of up to 8 tokens. Each group starts with one flag
//              byte; bit i (lowest bit first) says what token i is:
//                0 = literal: 1 byte, the byte itself
//                1 = match:   2 bytes offset (1 to 32768),
//                             1 byte length minus 3 (so 3 to 258)
//
// Numbers are little-endian (smallest byte first), like in Huffman.cpp.
class LZ77 {
public:
    static const int WINDOW_SIZE = 32768;  // how far back we look
    static const int MIN_MATCH = 3;        // shorter copies are not worth it
    static const int MAX_MATCH = 258;      // longest copy one token can hold
    static const int MAX_TRIES = 64;       // earlier spots we check per position

<<<<<<< HEAD
    // 'maxTries' = how many earlier spots to check per position. More tries
    // can find longer matches but take longer (Week 7 compression levels).
    static void compress(const vector<Byte>& in, vector<Byte>& out,
                         int maxTries = MAX_TRIES);
=======
    static void compress(const vector<Byte>& in, vector<Byte>& out);
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea

    // Returns false if the input is damaged or not an LZ77 file
    static bool decompress(const vector<Byte>& in, vector<Byte>& out);
};

#endif
