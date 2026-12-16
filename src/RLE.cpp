#include "RLE.h"

void RLE::compress(const vector<Byte>& in, vector<Byte>& out) {
    out.clear();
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
}

bool RLE::decompress(const vector<Byte>& in, vector<Byte>& out) {
    out.clear();
    if (in.size() % 2 != 0) {
        return false;
    }
    for (size_t i = 0; i < in.size(); i += 2) {
        if (in[i] == 0) {
            return false;
        }
        out.insert(out.end(), in[i], in[i + 1]);
    }
    return true;
}
