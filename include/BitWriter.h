#ifndef BITWRITER_H
#define BITWRITER_H

#include <vector>

using namespace std;

// Collects single bits and packs every 8 of them into one byte
class BitWriter {
public:
    vector<unsigned char> bytes;  // the finished bytes

    BitWriter();
    void writeBit(int bit);  // bit is 0 or 1
    void finish();           // call once at the end

private:
    int current;  // the byte we are filling
    int count;    // how many bits are in it
};

#endif
