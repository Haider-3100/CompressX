#include "Huffman.h"

#include "BitReader.h"
#include "BitWriter.h"

// One node of the Huffman tree
struct Node {
    unsigned int count;  // how many times it appears
    int value;           // the byte value (used only by leaves)
    int order;           // when it was created, used to break ties
    Node* left;          // left child, nullptr for a leaf
    Node* right;         // right child, nullptr for a leaf
};

// Deletes a node and everything below it
void freeTree(Node* node) {
    if (node == nullptr) {
        return;
    }
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

// ---------- Min heap: the smallest count is always at the top ----------

// A heap written as a binary tree made of pointers. It is "complete": every
// level is full except maybe the last, which fills from left to right.
// Every node is smaller than (or equal to) its two children.
// It only points to Huffman nodes; it does not own or delete them.
class MinHeap {
public:
    MinHeap() : root(nullptr), count(0) {}
    ~MinHeap() { freeSlots(root); }
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    size_t size() const { return count; }

    void add(Node* node) {
        // The new slot goes in the first free place on the last level
        Slot* slot = new Slot{node, nullptr, nullptr, nullptr};
        count++;
        if (count == 1) {
            root = slot;
        } else {
            Slot* parent = find(count / 2);
            slot->parent = parent;
            if (count % 2 == 0) {
                parent->left = slot;
            } else {
                parent->right = slot;
            }
        }

        // Move it up while it is smaller than its parent
        while (slot->parent != nullptr &&
               isSmaller(slot->item, slot->parent->item)) {
            swap(slot->item, slot->parent->item);
            slot = slot->parent;
        }
    }

    Node* removeSmallest() {
        Node* smallest = root->item;

        // The last slot is removed and its item takes the place of the top
        Slot* last = find(count);
        count--;
        if (last == root) {
            delete root;
            root = nullptr;
            return smallest;
        }
        root->item = last->item;
        if (last->parent->left == last) {
            last->parent->left = nullptr;
        } else {
            last->parent->right = nullptr;
        }
        delete last;

        // Move the top item down while one of its children is smaller
        Slot* slot = root;
        while (true) {
            Slot* best = slot;
            if (slot->left != nullptr && isSmaller(slot->left->item, best->item)) {
                best = slot->left;
            }
            if (slot->right != nullptr && isSmaller(slot->right->item, best->item)) {
                best = slot->right;
            }
            if (best == slot) {
                break;
            }
            swap(slot->item, best->item);
            slot = best;
        }
        return smallest;
    }

private:
    struct Slot {
        Node* item;
        Slot* parent;
        Slot* left;
        Slot* right;
    };

    Slot* root;
    size_t count;  // how many slots there are

    // True if node a should come before node b
    static bool isSmaller(const Node* a, const Node* b) {
        if (a->count == b->count) {
            return a->order < b->order;  // same count: the older node goes first
        }
        return a->count < b->count;
    }

    // Finds the slot at 'position' (1 = top, 2 and 3 = its children, ...).
    // The bits of the position after the first 1 tell the way down:
    // 0 means go left, 1 means go right.
    Slot* find(size_t position) const {
        int steps = 0;
        for (size_t p = position; p > 1; p = p / 2) {
            steps++;
        }
        Slot* slot = root;
        for (int i = steps - 1; i >= 0; i--) {
            slot = ((position >> i) & 1) == 0 ? slot->left : slot->right;
        }
        return slot;
    }

    static void freeSlots(Slot* slot) {
        if (slot == nullptr) {
            return;
        }
        freeSlots(slot->left);
        freeSlots(slot->right);
        delete slot;
    }
};

// ---------- Huffman tree and codes ----------

// Returns the root of the tree (nullptr if the file is empty).
// The caller must free it with freeTree().
Node* buildTree(const vector<unsigned int>& counts) {
    MinHeap heap;
    int created = 0;

    // One leaf for every byte value that appears
    for (int value = 0; value < 256; value++) {
        if (counts[value] > 0) {
            heap.add(new Node{counts[value], value, created++, nullptr, nullptr});
        }
    }
    if (heap.size() == 0) {
        return nullptr;
    }

    // Keep joining the two smallest nodes until only one is left
    while (heap.size() > 1) {
        Node* first = heap.removeSmallest();
        Node* second = heap.removeSmallest();

        heap.add(new Node{first->count + second->count, 0, created++, first, second});
    }
    return heap.removeSmallest();
}

// Walk down the tree: left adds a 0, right adds a 1
void makeCodes(const Node* node, vector<bool>& path,
               vector<vector<bool>>& codes) {
    if (node->left == nullptr) {  // leaf: the path is its code
        codes[node->value] = path;
        return;
    }

    path.push_back(false);
    makeCodes(node->left, path, codes);
    path.pop_back();

    path.push_back(true);
    makeCodes(node->right, path, codes);
    path.pop_back();
}

// Builds the tree and the code of every byte value. Returns the root
// (nullptr if the file is empty, then there are no codes).
// Compress and decompress both use it, so they always get the same tree.
Node* buildCodes(const vector<unsigned int>& counts,
                 vector<vector<bool>>& codes) {
    Node* root = buildTree(counts);
    codes.assign(256, vector<bool>());
    if (root != nullptr) {
        vector<bool> path;
        makeCodes(root, path, codes);
    }
    return root;
}

// ---------- Saving and loading numbers ----------

// Save a number using 'size' bytes (smallest part first)
void saveNumber(vector<unsigned char>& out, unsigned int number, int size) {
    for (int i = 0; i < size; i++) {
        out.push_back((number >> (8 * i)) & 255);
    }
}

// Load a number of 'size' bytes and move 'position' forward
unsigned int loadNumber(const vector<unsigned char>& in, size_t& position,
                        int size) {
    unsigned int number = 0;
    for (int i = 0; i < size; i++) {
        number |= static_cast<unsigned int>(in[position]) << (8 * i);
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
    for (unsigned char byte : in) {
        counts[byte]++;
    }

    // Step 2: save the counts, so we can build the same tree later
    vector<unsigned char> table;
    int different = 0;
    for (int value = 0; value < 256; value++) {
        if (counts[value] > 0) {
            different++;
            saveNumber(table, value, 1);
            saveNumber(table, counts[value], 4);
        }
    }
    saveNumber(out, different, 2);
    out.insert(out.end(), table.begin(), table.end());

    // Step 3: build the tree and the codes (the tree is not needed after this)
    vector<vector<bool>> codes;
    Node* root = buildCodes(counts, codes);
    if (root == nullptr) {
        return true;  // empty file
    }
    freeTree(root);

    // Step 4: write the code of every byte
    BitWriter writer;
    for (unsigned char byte : in) {
        for (bool bit : codes[byte]) {
            writer.writeBit(bit);
        }
    }
    writer.finish();

    out.insert(out.end(), writer.bytes.begin(), writer.bytes.end());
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
    vector<vector<bool>> codes;
    Node* root = buildCodes(counts, codes);

    // Step 3: check that no data is missing or extra
    unsigned long long bits = 0;
    for (int value = 0; value < 256; value++) {
        bits += static_cast<unsigned long long>(counts[value]) * codes[value].size();
    }
    if (in.size() - position != (bits + 7) / 8) {
        freeTree(root);
        return false;
    }

    // Step 4: follow the bits down the tree; each leaf gives one byte
    BitReader reader(position);
    for (unsigned long long i = 0; i < total; i++) {
        Node* node = root;
        while (node->left != nullptr) {
            int bit = reader.readBit(in);
            if (bit == -1) {
                freeTree(root);
                return false;
            }
            node = bit == 0 ? node->left : node->right;
        }
        out.push_back(node->value);
    }
    freeTree(root);
    return true;
}
