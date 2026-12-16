#ifndef RLE_H
#define RLE_H

#include <vector>

#include "FileManager.h"  // for Byte

using namespace std;

// Stores each run as two bytes: how many, then which byte. AAAB -> 3A 1B
inline vector<Byte> compress(const vector<Byte>& in) {
    vector<Byte> out;
    for (size_t i = 0; i < in.size();) {
        Byte count = 1;
        // Stop at 255, the largest number one byte can hold
        while (count < 255 && i + count < in.size() && in[i + count] == in[i]) {
            count++;
        }
        out.push_back(count);
        out.push_back(in[i]);
        i += count;
    }
    return out;
}

// Writes each byte back 'count' times. Assumes 'in' was made by compress().
inline vector<Byte> decompress(const vector<Byte>& in) {
    vector<Byte> out;
    for (size_t i = 0; i + 1 < in.size(); i += 2) {
        out.insert(out.end(), in[i], in[i + 1]);
    }
    return out;
}

#endif