#include "BitReader.h"

BitReader::BitReader(size_t start) {
    position = start;
    used = 0;
}

int BitReader::readBit(const vector<unsigned char>& data) {
    if (position >= data.size()) {
        return -1;
    }

    // Read the bits from left to right
    int bit = (data[position] >> (7 - used)) & 1;
    used++;

    if (used == 8) {
        used = 0;
        position++;
    }
    return bit;
}
