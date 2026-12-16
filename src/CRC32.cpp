#include "CRC32.h"

// The reversed form of the standard CRC32 polynomial
const uint32_t POLYNOMIAL = 0xEDB88320;

uint32_t CRC32::compute(const vector<Byte>& data) {
    // The table holds the result for every possible byte (0 to 255),
    // so we do one lookup per byte instead of 8 bit steps.
    // It is filled only the first time this function is called.
    static uint32_t table[256];
    static bool tableReady = false;
    if (!tableReady) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t value = i;
            for (int bit = 0; bit < 8; bit++) {
                if (value & 1) {
                    value = (value >> 1) ^ POLYNOMIAL;
                } else {
                    value = value >> 1;
                }
            }
            table[i] = value;
        }
        tableReady = true;
    }

    // Start with all bits set, and flip them all again at the end
    uint32_t crc = 0xFFFFFFFF;
    for (Byte b : data) {
        crc = table[(crc ^ b) & 255] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFF;
}
