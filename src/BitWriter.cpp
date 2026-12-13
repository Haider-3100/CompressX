#include "BitWriter.h"

BitWriter::BitWriter() {
    current = 0;
    count = 0;
}

void BitWriter::writeBit(int bit) {
    // Multiply by 2 to move the old bits left, then add the new bit
    current = current * 2 + bit;
    count++;

    if (count == 8) {
        bytes.push_back(current);
        current = 0;
        count = 0;
    }
}

void BitWriter::finish() {
    // If the last byte is not full, fill it with zeros
    while (count > 0) {
        writeBit(0);
    }
}
