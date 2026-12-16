#ifndef CRC32_H
#define CRC32_H

#include <cstdint>
#include <vector>

#include "FileManager.h"  // for Byte

using namespace std;

// CRC32 checksum (Week 8), the same one ZIP and PNG use.
// If even one bit of a file changes, its CRC32 almost always changes too,
// so the archive saves it and checks it again when unpacking.
// Example: the CRC32 of "123456789" is CBF43926 (hex).
class CRC32 {
public:
    static uint32_t compute(const vector<Byte>& data);
};

#endif
