#include "Compressor.h"

#include "Huffman.h"
#include "LZ77.h"
#include "RLE.h"

bool Compressor::compress(Algorithm algorithm, const vector<Byte>& in,
                          vector<Byte>& out) {
    switch (algorithm) {
    case Algorithm::Stored:
        out = in;
        return true;
    case Algorithm::RLE:
        out = ::compress(in);  // "::" means the RLE function, not this one
        return true;
    case Algorithm::Huffman:
        return Huffman::compress(in, out);
    case Algorithm::LZ77:
        LZ77::compress(in, out);
        return true;
    }
    return false;
}

bool Compressor::decompress(Algorithm algorithm, const vector<Byte>& in,
                            uint64_t originalSize, vector<Byte>& out) {
    out.clear();
    switch (algorithm) {
    case Algorithm::Stored:
        out = in;
        break;

    case Algorithm::RLE: {
        // RLE data is always in pairs and a count is never 0.
        // Add up the counts first, so damaged data cannot make us
        // fill up memory before we notice.
        if (in.size() % 2 != 0) {
            return false;
        }
        uint64_t total = 0;
        for (size_t i = 0; i < in.size(); i += 2) {
            if (in[i] == 0) {
                return false;
            }
            total += in[i];
        }
        if (total != originalSize) {
            return false;
        }
        out = ::decompress(in);
        break;
    }

    case Algorithm::Huffman:
        if (!Huffman::decompress(in, out)) {
            return false;
        }
        break;

    case Algorithm::LZ77:
        if (!LZ77::decompress(in, out)) {
            return false;
        }
        break;

    default:
        return false;
    }
    return out.size() == originalSize;
}

bool Compressor::isKnown(uint8_t id) {
    return id <= static_cast<uint8_t>(Algorithm::LZ77);
}

string Compressor::name(Algorithm algorithm) {
    switch (algorithm) {
    case Algorithm::Stored:
        return "store";
    case Algorithm::RLE:
        return "rle";
    case Algorithm::Huffman:
        return "huffman";
    case Algorithm::LZ77:
        return "lz77";
    }
    return "unknown";
}

bool Compressor::fromName(const string& name, Algorithm& algorithm) {
    if (name == "store") {
        algorithm = Algorithm::Stored;
    } else if (name == "rle") {
        algorithm = Algorithm::RLE;
    } else if (name == "huffman") {
        algorithm = Algorithm::Huffman;
    } else if (name == "lz77") {
        algorithm = Algorithm::LZ77;
    } else {
        return false;
    }
    return true;
}
