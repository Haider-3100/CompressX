#ifndef BITREADER_H
#define BITREADER_H

#include <vector>

using namespace std;

// Reads bytes one bit at a time, in the same order BitWriter wrote them
class BitReader {
public:
    BitReader(size_t start);  // start = position of the first byte to read

    // Returns the next bit (0 or 1), or -1 if there is nothing left
    int readBit(const vector<unsigned char>& data);

private:
    size_t position;  // which byte we are on
    int used;         // how many bits of it we have read
};

#endif
