#ifndef RLE_H
#define RLE_H

#include <vector>

#include "FileManager.h"  // for Byte

using namespace std;

// Run-Length Encoding: each run of the same byte is stored as two bytes,
// how many (1 to 255), then which byte. AAAB -> 3A 1B
class RLE {
public:
    static void compress(const vector<Byte>& in, vector<Byte>& out);

    // Returns false if the input is damaged (odd length, or a count of 0)
    static bool decompress(const vector<Byte>& in, vector<Byte>& out);
};

#endif