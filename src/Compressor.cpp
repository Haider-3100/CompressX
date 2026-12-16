#include "Compressor.h"

#include "Huffman.h"
#include "LZ77.h"
#include "RLE.h"

// How many earlier spots LZ77 checks at each level
static int lz77Tries(int level) {
    if (level <= 1) {
        return 8;
    }
    if (level == 2) {
        return LZ77::MAX_TRIES;  // 64, the same as Week 6
    }
    return 1024;
}

bool Compressor::compress(Algorithm algorithm, const vector<Byte>& in,
                          vector<Byte>& out, int level) {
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
<<<<<<< HEAD
        LZ77::compress(in, out, lz77Tries(level));
        return true;
    case Algorithm::Hybrid: {
        // LZ77 removes repeated pieces, then Huffman gives the bytes
        // that are left shorter codes
        vector<Byte> middle;
        LZ77::compress(in, middle, lz77Tries(level));
        return Huffman::compress(middle, out);
    }
    case Algorithm::Auto:
        compressBest(in, out, level);
=======
        LZ77::compress(in, out);
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
        return true;
    }
    return false;
}

Algorithm Compressor::compressBest(const vector<Byte>& in, vector<Byte>& out,
                                   int level) {
    vector<Algorithm> choices = {Algorithm::RLE, Algorithm::Huffman, Algorithm::LZ77};
    if (level >= 2) {
        choices.push_back(Algorithm::Hybrid);
    }

    // Start with "store": anything we keep has to beat it
    Algorithm best = Algorithm::Stored;
    out = in;
    for (Algorithm choice : choices) {
        vector<Byte> result;
        if (compress(choice, in, result, level) && result.size() < out.size()) {
            best = choice;
            out = result;
        }
    }
    return best;
}

bool Compressor::decode(Algorithm algorithm, const vector<Byte>& in,
                        vector<Byte>& out) {
    out.clear();
    switch (algorithm) {
    case Algorithm::Stored:
        out = in;
        return true;
    case Algorithm::RLE:
        out = ::decompress(in);
        return true;
    case Algorithm::Huffman:
        return Huffman::decompress(in, out);
    case Algorithm::LZ77:
        return LZ77::decompress(in, out);
    case Algorithm::Hybrid: {
        // Undo the steps in reverse order: Huffman first, then LZ77
        vector<Byte> middle;
        return Huffman::decompress(in, middle) && LZ77::decompress(middle, out);
    }
    default:
        return false;
    }
}

bool Compressor::decompress(Algorithm algorithm, const vector<Byte>& in,
                            uint64_t originalSize, vector<Byte>& out) {
    out.clear();
    if (algorithm == Algorithm::RLE) {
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
    }
<<<<<<< HEAD
    if (!decode(algorithm, in, out)) {
=======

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
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
        return false;
    }
    return out.size() == originalSize;
}

bool Compressor::isKnown(uint8_t id) {
<<<<<<< HEAD
    return id <= static_cast<uint8_t>(Algorithm::Hybrid);
=======
    return id <= static_cast<uint8_t>(Algorithm::LZ77);
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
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
<<<<<<< HEAD
    case Algorithm::Hybrid:
        return "hybrid";
    case Algorithm::Auto:
        return "auto";
=======
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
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
<<<<<<< HEAD
    } else if (name == "hybrid") {
        algorithm = Algorithm::Hybrid;
    } else if (name == "auto") {
        algorithm = Algorithm::Auto;
=======
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
    } else {
        return false;
    }
    return true;
}
