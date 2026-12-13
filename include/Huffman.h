#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <vector>

using namespace std;

// Huffman coding: bytes that appear often get short codes,
// bytes that appear rarely get long codes.
//
// What a compressed file contains:
//   2 bytes    how many different byte values there are
//   5 bytes    for each of them: the value (1) and its count (4)
//   the rest   the codes, packed into bytes
class Huffman {
public:
    // Returns false if the file is too big (4 GB or more)
    static bool compress(const vector<unsigned char>& in,
                         vector<unsigned char>& out);

    // Returns false if the input is damaged or not a Huffman file
    static bool decompress(const vector<unsigned char>& in,
                           vector<unsigned char>& out);
};

#endif
