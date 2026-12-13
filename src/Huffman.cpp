#include "Huffman.h"

#include "BitReader.h"
#include "BitWriter.h"

// One node of the Huffman tree
struct Node {
    unsigned int count;  // how many times it appears
    int value;           // the byte value (used only by leaves)
    int left;            // position of left child in the tree, -1 if none
    int right;           // position of right child in the tree, -1 if none
};

// ---------- Min heap: the smallest count is always at the top ----------

// True if node a should come before node b
bool isSmaller(const vector<Node>& tree, int a, int b) {
    if (tree[a].count == tree[b].count) {
        return a < b;  // same count: the older node goes first
    }
    return tree[a].count < tree[b].count;
}

void swapItems(vector<int>& heap, int i, int j) {
    int temp = heap[i];
    heap[i] = heap[j];
    heap[j] = temp;
}

void addToHeap(vector<int>& heap, const vector<Node>& tree, int node) {
    heap.push_back(node);

    // Move the new node up while it is smaller than its parent
    int i = heap.size() - 1;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!isSmaller(tree, heap[i], heap[parent])) {
            break;
        }
        swapItems(heap, i, parent);
        i = parent;
    }
}

int removeSmallest(vector<int>& heap, const vector<Node>& tree) {
    int smallest = heap[0];
    heap[0] = heap.back();
    heap.pop_back();

    // Move the top node down while one of its children is smaller
    int size = heap.size();
    int i = 0;
    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int best = i;

        if (left < size && isSmaller(tree, heap[left], heap[best])) {
            best = left;
        }
        if (right < size && isSmaller(tree, heap[right], heap[best])) {
            best = right;
        }
        if (best == i) {
            break;
        }
        swapItems(heap, i, best);
        i = best;
    }
    return smallest;
}

// ---------- Huffman tree and codes ----------

// Fills 'tree' and returns the position of the root (-1 if the file is empty)
int buildTree(const vector<unsigned int>& counts, vector<Node>& tree) {
    vector<int> heap;

    // One leaf for every byte value that appears
    for (int value = 0; value < 256; value++) {
        if (counts[value] > 0) {
            Node leaf = {counts[value], value, -1, -1};
            tree.push_back(leaf);
            addToHeap(heap, tree, tree.size() - 1);
        }
    }
    if (heap.empty()) {
        return -1;
    }

    // Keep joining the two smallest nodes until only one is left
    while (heap.size() > 1) {
        int first = removeSmallest(heap, tree);
        int second = removeSmallest(heap, tree);

        Node parent = {tree[first].count + tree[second].count, 0, first, second};
        tree.push_back(parent);
        addToHeap(heap, tree, tree.size() - 1);
    }
    return heap[0];
}

// Walk down the tree: left adds a 0, right adds a 1
void makeCodes(const vector<Node>& tree, int node, vector<int>& path,
               vector<vector<int>>& codes) {
    if (tree[node].left == -1) {  // leaf: the path is its code
        codes[tree[node].value] = path;
        return;
    }

    path.push_back(0);
    makeCodes(tree, tree[node].left, path, codes);
    path.pop_back();

    path.push_back(1);
    makeCodes(tree, tree[node].right, path, codes);
    path.pop_back();
}

// ---------- Saving and loading numbers ----------

// Save a number using 'size' bytes (smallest part first)
void saveNumber(vector<unsigned char>& out, unsigned int number, int size) {
    for (int i = 0; i < size; i++) {
        out.push_back(number % 256);
        number = number / 256;
    }
}

// Load a number of 'size' bytes and move 'position' forward
unsigned int loadNumber(const vector<unsigned char>& in, size_t& position,
                        int size) {
    unsigned int number = 0;
    unsigned int place = 1;
    for (int i = 0; i < size; i++) {
        number = number + in[position] * place;
        place = place * 256;
        position++;
    }
    return number;
}

// ---------- Compress ----------

bool Huffman::compress(const vector<unsigned char>& in,
                       vector<unsigned char>& out) {
    out.clear();
    if (in.size() > 4294967295u) {
        return false;
    }

    // Step 1: count every byte value
    vector<unsigned int> counts(256, 0);
    for (size_t i = 0; i < in.size(); i++) {
        counts[in[i]]++;
    }

    // Step 2: save the counts, so we can build the same tree later
    int different = 0;
    for (int value = 0; value < 256; value++) {
        if (counts[value] > 0) {
            different++;
        }
    }
    saveNumber(out, different, 2);
    for (int value = 0; value < 256; value++) {
        if (counts[value] > 0) {
            saveNumber(out, value, 1);
            saveNumber(out, counts[value], 4);
        }
    }

    // Step 3: build the tree and the codes
    vector<Node> tree;
    int root = buildTree(counts, tree);
    if (root == -1) {
        return true;  // empty file
    }
    vector<vector<int>> codes(256);
    vector<int> path;
    makeCodes(tree, root, path, codes);

    // Step 4: write the code of every byte
    BitWriter writer;
    for (size_t i = 0; i < in.size(); i++) {
        for (size_t j = 0; j < codes[in[i]].size(); j++) {
            writer.writeBit(codes[in[i]][j]);
        }
    }
    writer.finish();

    for (size_t i = 0; i < writer.bytes.size(); i++) {
        out.push_back(writer.bytes[i]);
    }
    return true;
}

// ---------- Decompress ----------

bool Huffman::decompress(const vector<unsigned char>& in,
                         vector<unsigned char>& out) {
    out.clear();

    // Step 1: load the counts and check that they make sense
    if (in.size() < 2) {
        return false;
    }
    size_t position = 0;
    int different = loadNumber(in, position, 2);
    if (different > 256 || in.size() < 2 + different * 5u) {
        return false;
    }

    vector<unsigned int> counts(256, 0);
    unsigned long long total = 0;  // size of the original file
    int previous = -1;
    for (int i = 0; i < different; i++) {
        int value = loadNumber(in, position, 1);
        unsigned int count = loadNumber(in, position, 4);
        if (value <= previous || count == 0) {
            return false;
        }
        previous = value;
        counts[value] = count;
        total = total + count;
    }
    if (total > 4294967295u) {
        return false;
    }

    // Step 2: build the same tree again
    vector<Node> tree;
    int root = buildTree(counts, tree);

    // Step 3: check that no data is missing or extra
    unsigned long long bits = 0;
    if (root != -1) {
        vector<vector<int>> codes(256);
        vector<int> path;
        makeCodes(tree, root, path, codes);
        for (int value = 0; value < 256; value++) {
            unsigned long long times = counts[value];
            bits = bits + times * codes[value].size();
        }
    }
    if (in.size() - position != (bits + 7) / 8) {
        return false;
    }

    // Step 4: follow the bits down the tree; each leaf gives one byte
    BitReader reader(position);
    for (unsigned long long i = 0; i < total; i++) {
        int node = root;
        while (tree[node].left != -1) {
            int bit = reader.readBit(in);
            if (bit == -1) {
                return false;
            }
            if (bit == 0) {
                node = tree[node].left;
            } else {
                node = tree[node].right;
            }
        }
        out.push_back(tree[node].value);
    }
    return true;
}
