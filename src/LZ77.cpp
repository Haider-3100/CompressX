#include "LZ77.h"

#include <cstdint>

// ---------- Finding matches quickly ----------
//
// Checking every one of the last 32768 positions would be very slow.
// Instead, positions are grouped by their first 3 bytes (a "hash"), and
// we only check earlier positions that start with the same 3 bytes.
//
//   head[h]                    = the newest position with hash h
//   previous[p % WINDOW_SIZE]  = the position before p with the same hash
//
// Following 'previous' from 'head' walks a chain from newest to oldest.
// 'previous' only needs WINDOW_SIZE slots, because older positions are
// too far back to be used anyway.

static const int HASH_SIZE = 1 << 15;  // 32768 different hash values

// Squeezes the 3 bytes at 'pos' into a number from 0 to HASH_SIZE - 1
static int hash3(const vector<Byte>& data, size_t pos) {
    return ((data[pos] << 10) ^ (data[pos + 1] << 5) ^ data[pos + 2]) &
           (HASH_SIZE - 1);
}

// Adds a number to the end of 'out', smallest byte first
static void writeNumber(vector<Byte>& out, uint64_t value, int bytes) {
    for (int i = 0; i < bytes; i++) {
        out.push_back(static_cast<Byte>(value >> (8 * i)));
    }
}

<<<<<<< HEAD
void LZ77::compress(const vector<Byte>& in, vector<Byte>& out, int maxTries) {
=======
void LZ77::compress(const vector<Byte>& in, vector<Byte>& out) {
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
    out.clear();
    writeNumber(out, in.size(), 8);

    vector<long long> head(HASH_SIZE, -1);       // -1 means none yet
    vector<long long> previous(WINDOW_SIZE, -1);

    size_t flagPos = 0;  // where the current flag byte is in 'out'
    int tokens = 8;      // tokens in the current group (8 = start a new one)
    size_t pos = 0;

    while (pos < in.size()) {
        if (tokens == 8) {
            flagPos = out.size();
            out.push_back(0);
            tokens = 0;
        }

        // Look for the longest earlier copy of the bytes at 'pos'
        size_t bestLength = 0;
        size_t bestOffset = 0;
        if (pos + MIN_MATCH <= in.size()) {
            size_t maxLength = in.size() - pos;
            if (maxLength > MAX_MATCH) {
                maxLength = MAX_MATCH;
            }
            long long candidate = head[hash3(in, pos)];
            int tries = 0;
            while (candidate >= 0 && pos - size_t(candidate) <= WINDOW_SIZE &&
<<<<<<< HEAD
                   tries < maxTries) {
=======
                   tries < MAX_TRIES) {
>>>>>>> ef0749803f2e756fb575154db0cdca71c9ab67ea
                // The copy may run past 'pos' (overlap), that is fine:
                // "abcabcabc" becomes "abc" + "go back 3, copy 6"
                size_t length = 0;
                while (length < maxLength &&
                       in[candidate + length] == in[pos + length]) {
                    length++;
                }
                if (length > bestLength) {
                    bestLength = length;
                    bestOffset = pos - size_t(candidate);
                    if (length == maxLength) {
                        break;  // cannot do better
                    }
                }
                candidate = previous[candidate % WINDOW_SIZE];
                tries++;
            }
        }

        size_t step;
        if (bestLength >= MIN_MATCH) {
            out[flagPos] |= 1 << tokens;  // mark this token as a match
            writeNumber(out, bestOffset, 2);
            out.push_back(static_cast<Byte>(bestLength - MIN_MATCH));
            step = bestLength;
        } else {
            out.push_back(in[pos]);  // literal
            step = 1;
        }
        tokens++;

        // Remember every position we are moving past, so later
        // positions can find them
        for (size_t i = 0; i < step; i++, pos++) {
            if (pos + MIN_MATCH <= in.size()) {
                int h = hash3(in, pos);
                previous[pos % WINDOW_SIZE] = head[h];
                head[h] = pos;
            }
        }
    }
}

bool LZ77::decompress(const vector<Byte>& in, vector<Byte>& out) {
    out.clear();
    if (in.size() < 8) {
        return false;
    }
    uint64_t size = 0;
    for (int i = 0; i < 8; i++) {
        size |= uint64_t(in[i]) << (8 * i);
    }

    size_t pos = 8;
    while (out.size() < size) {
        if (pos >= in.size()) {
            return false;  // the file was cut off
        }
        Byte flags = in[pos++];

        for (int i = 0; i < 8 && out.size() < size; i++) {
            if ((flags & (1 << i)) == 0) {
                // Literal
                if (pos >= in.size()) {
                    return false;
                }
                out.push_back(in[pos++]);
                continue;
            }

            // Match
            if (pos + 3 > in.size()) {
                return false;
            }
            size_t offset = in[pos] | (in[pos + 1] << 8);
            size_t length = in[pos + 2] + MIN_MATCH;
            pos += 3;

            // A good file never points before the start, or past the end
            if (offset == 0 || offset > WINDOW_SIZE || offset > out.size() ||
                out.size() + length > size) {
                return false;
            }

            // Copy one byte at a time, so overlapping copies work: the
            // bytes we just wrote can be copied again in the same match
            size_t from = out.size() - offset;
            for (size_t k = 0; k < length; k++) {
                Byte b = out[from + k];
                out.push_back(b);
            }
        }
    }
    return pos == in.size();  // nothing extra left over
}
