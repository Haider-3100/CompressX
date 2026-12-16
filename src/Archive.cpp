#include "Archive.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <set>

#include "CRC32.h"
#include "Stats.h"

namespace fs = std::filesystem;

// ---------- Saving and loading numbers ----------

// Save a number using 'size' bytes (smallest part first)
static void saveNumber(vector<Byte>& out, uint64_t number, int size) {
    for (int i = 0; i < size; i++) {
        out.push_back((number >> (8 * i)) & 255);
    }
}

// Load a number of 'size' bytes and move 'position' forward.
// Returns false if the data ends too soon.
static bool loadNumber(const vector<Byte>& in, size_t& position, int size,
                       uint64_t& number) {
    if (in.size() - position < static_cast<size_t>(size)) {
        return false;
    }
    number = 0;
    for (int i = 0; i < size; i++) {
        number |= static_cast<uint64_t>(in[position]) << (8 * i);
        position++;
    }
    return true;
}

// Tells the GUI (if there is one) which entry is next.
// Returns false if the user pressed Cancel.
static bool keepGoing(ArchiveReport* report, size_t done, size_t total,
                      const string& name) {
    if (report == nullptr || !report->progress || report->progress(done, total, name)) {
        return true;
    }
    cout << "Cancelled\n";
    return false;
}

// The command line prints the table, the GUI gets the numbers
static void showStats(ArchiveReport* report, const vector<FileStats>& stats) {
    if (report == nullptr) {
        Stats::printTable(stats);
    } else {
        report->stats = stats;
    }
}

// ---------- Create ----------

// Something we are going to put in the archive
struct Item {
    fs::path diskPath;   // where it is on this computer
    string archivePath;  // its path inside the archive
    bool isFolder;
};

static bool compareItems(const Item& a, const Item& b) {
    return a.archivePath < b.archivePath;
}

// The name an input gets in the archive: its last part.
// "docs/notes/" -> "notes", "." -> the name of the current folder
static string archiveName(const fs::path& input) {
    fs::path full = fs::absolute(input).lexically_normal();
    if (full.filename().empty()) {  // it ended with a slash
        full = full.parent_path();
    }
    return full.filename().generic_string();
}

bool Archive::create(const string& archivePath, const vector<string>& inputs,
                     Algorithm algorithm, int level, ArchiveReport* report) {
    // Step 1: make the list of everything to add
    vector<Item> items;
    fs::path archiveFull = fs::weakly_canonical(archivePath);
    try {
        for (const string& input : inputs) {
            string name = archiveName(input);
            if (fs::is_regular_file(input)) {
                items.push_back({input, name, false});
            } else if (fs::is_directory(input)) {
                size_t first = items.size();
                items.push_back({input, name, true});
                // Goes through every file and folder inside, however deep
                for (const auto& found : fs::recursive_directory_iterator(input)) {
                    fs::file_status status = found.symlink_status();
                    string inside = fs::relative(found.path(), input).generic_string();
                    if (fs::is_symlink(status)) {
                        cout << "Skipping link: " << found.path().string() << "\n";
                    } else if (fs::is_directory(status)) {
                        items.push_back({found.path(), name + "/" + inside, true});
                    } else if (fs::is_regular_file(status) &&
                               fs::weakly_canonical(found.path()) != archiveFull) {
                        items.push_back({found.path(), name + "/" + inside, false});
                    }
                }
                // Sorted, so the same folder always gives the same archive
                sort(items.begin() + first, items.end(), compareItems);
            } else {
                cout << "Not found: " << input << "\n";
                return false;
            }
        }
    } catch (const fs::filesystem_error& error) {
        cout << "Could not read the files: " << error.what() << "\n";
        return false;
    }

    // Step 2: check the names before packing anything
    set<string> seen;
    for (const Item& item : items) {
        if (!isSafePath(item.archivePath)) {
            cout << "Cannot store this name in an archive: " << item.archivePath << "\n";
            return false;
        }
        if (!seen.insert(item.archivePath).second) {
            cout << "Two inputs have the same name: " << item.archivePath << "\n";
            return false;
        }
    }

    // Step 3: build the whole archive in memory
    vector<Byte> out = {'C', 'M', 'P', 'X'};
    saveNumber(out, 1, 1);  // version
    saveNumber(out, 0, 1);  // flags
    saveNumber(out, items.size(), 4);

    vector<FileStats> stats;
    int folders = 0;
    size_t done = 0;
    for (const Item& item : items) {
        if (!keepGoing(report, done++, items.size(), item.archivePath)) {
            return false;
        }
        vector<Byte> data, packed;
        Algorithm used = Algorithm::Stored;
        FileStats stat;

        if (!item.isFolder) {
            if (!FileManager::readFile(item.diskPath, data)) {
                cout << "Could not read: " << item.diskPath.string() << "\n";
                return false;
            }
            auto start = Stats::now();
            if (algorithm == Algorithm::Auto) {
                // Try them all and keep the smallest (Week 7)
                used = Compressor::compressBest(data, packed, level);
            } else {
                used = algorithm;
                if (!Compressor::compress(used, data, packed, level)) {
                    cout << "Could not compress: " << item.archivePath << "\n";
                    return false;
                }
                // Never let a file get bigger; keep it as it is instead
                if (packed.size() > data.size()) {
                    used = Algorithm::Stored;
                    packed = data;
                }
            }
            stat.compressMs = Stats::millisecondsSince(start);

            // Quick check: unpack it again right away. This measures the
            // decompression time and makes sure we never save a broken file.
            vector<Byte> check;
            start = Stats::now();
            bool same = Compressor::decompress(used, packed, data.size(), check) &&
                        check == data;
            stat.decompressMs = Stats::millisecondsSince(start);
            if (!same) {
                cout << "Check failed, the file does not unpack correctly: "
                     << item.archivePath << "\n";
                return false;
            }
        }

        saveNumber(out, item.isFolder ? 1 : 0, 1);
        saveNumber(out, static_cast<uint8_t>(used), 1);
        saveNumber(out, item.archivePath.size(), 2);
        out.insert(out.end(), item.archivePath.begin(), item.archivePath.end());
        saveNumber(out, data.size(), 8);
        saveNumber(out, packed.size(), 8);
        saveNumber(out, CRC32::compute(data), 4);  // of the original bytes
        out.insert(out.end(), packed.begin(), packed.end());

        if (item.isFolder) {
            folders++;
        } else {
            stat.name = item.archivePath;
            stat.originalSize = data.size();
            stat.compressedSize = packed.size();
            stat.algorithm = used;
            stats.push_back(stat);
        }
    }

    // Step 4: write it (only now, so a failure never leaves half an archive)
    if (!FileManager::writeFile(archivePath, out)) {
        cout << "Could not write: " << archivePath << "\n";
        return false;
    }
    showStats(report, stats);
    cout << stats.size() << " files and " << folders << " folders added to "
         << archivePath << " (" << out.size() << " bytes)\n";
    return true;
}

// ---------- Reading and checking an archive ----------

// Reads the file and fills 'entries'. Every number is checked before we
// trust it, so a damaged or cut-off archive gives false and not a crash.
static bool readArchive(const string& archivePath, vector<Byte>& in,
                        vector<ArchiveEntry>& entries) {
    entries.clear();
    if (!FileManager::readFile(archivePath, in)) {
        cout << "Could not open: " << archivePath << "\n";
        return false;
    }

    // Header
    const string magic = "CMPX";
    size_t position = 4;
    uint64_t version, flags, count;
    if (in.size() < 4 || !equal(magic.begin(), magic.end(), in.begin())) {
        cout << "Not a CompressX archive: " << archivePath << "\n";
        return false;
    }
    if (!loadNumber(in, position, 1, version) || !loadNumber(in, position, 1, flags) ||
        !loadNumber(in, position, 4, count)) {
        cout << "Archive is damaged: the header is cut off\n";
        return false;
    }
    if (version != 1 || flags != 0) {
        cout << "This archive was made by a newer CompressX\n";
        return false;
    }

    // Entries
    for (uint64_t i = 0; i < count; i++) {
        uint64_t type = 0, algorithm = 0, pathLength = 0;
        uint64_t originalSize = 0, packedSize = 0, crc = 0;
        string why;  // what is wrong with this entry, if anything

        if (!loadNumber(in, position, 1, type) ||
            !loadNumber(in, position, 1, algorithm) ||
            !loadNumber(in, position, 2, pathLength) ||
            in.size() - position < pathLength) {
            why = "the file ends too soon";
        }
        string path;
        if (why.empty()) {
            path.assign(in.begin() + position, in.begin() + position + pathLength);
            position += pathLength;
            if (!loadNumber(in, position, 8, originalSize) ||
                !loadNumber(in, position, 8, packedSize) ||
                !loadNumber(in, position, 4, crc)) {
                why = "the file ends too soon";
            }
        }
        if (why.empty()) {
            if (type > 1) {
                why = "unknown entry type";
            } else if (!Compressor::isKnown(algorithm)) {
                why = "unknown algorithm";
            } else if (!Archive::isSafePath(path)) {
                why = "unsafe path \"" + path + "\"";
            } else if (type == 1 && (algorithm != 0 || originalSize != 0 || packedSize != 0)) {
                why = "a folder cannot have data";
            } else if (algorithm == 0 && originalSize != packedSize) {
                why = "stored sizes do not match";
            } else if (packedSize > in.size() - position) {
                why = "the data is cut off";
            }
        }
        if (!why.empty()) {
            cout << "Archive is damaged (entry " << i + 1 << "): " << why << "\n";
            return false;
        }

        entries.push_back({path, type == 1, static_cast<Algorithm>(algorithm),
                           originalSize, packedSize, position,
                           static_cast<uint32_t>(crc), "-"});
        position += packedSize;
    }

    if (position != in.size()) {
        cout << "Archive is damaged: extra bytes after the last entry\n";
        return false;
    }
    return true;
}

// Unpacks one file into 'data' and compares it with its saved CRC32.
// Returns "ok", "BAD" (wrong CRC), "none" (an old archive with no CRC)
// or "damaged" (the data does not even unpack).
static string unpackAndCheck(const vector<Byte>& in, const ArchiveEntry& entry,
                             vector<Byte>& data) {
    vector<Byte> packed(in.begin() + entry.dataStart,
                        in.begin() + entry.dataStart + entry.compressedSize);
    if (!Compressor::decompress(entry.algorithm, packed, entry.originalSize, data)) {
        return "damaged";
    }
    uint32_t crc = CRC32::compute(data);
    if (crc == entry.crc) {
        return "ok";  // an empty file has CRC 0, so it lands here too
    }
    if (entry.crc == 0) {
        return "none";
    }
    return "BAD";
}

bool Archive::list(const string& archivePath, vector<ArchiveEntry>& entries,
                   ArchiveReport* report) {
    vector<Byte> in;
    if (!readArchive(archivePath, in, entries)) {
        return false;
    }
    size_t done = 0;
    for (ArchiveEntry& entry : entries) {
        if (!keepGoing(report, done++, entries.size(), entry.path)) {
            return false;
        }
        if (!entry.isFolder) {
            vector<Byte> data;
            entry.check = unpackAndCheck(in, entry, data);
            if (entry.check == "damaged") {
                entry.check = "BAD";
            }
        }
    }
    return true;
}

// ---------- Extract ----------

bool Archive::extract(const string& archivePath, const string& outputFolder,
                      const vector<string>& only, ArchiveReport* report) {
    // Check the whole archive before writing anything
    vector<Byte> in;
    vector<ArchiveEntry> entries;
    if (!readArchive(archivePath, in, entries)) {
        return false;
    }

    // Decide which entries to unpack
    vector<bool> wanted(entries.size(), only.empty());
    for (string name : only) {
        // Windows users may type "\", but the archive always uses "/"
        replace(name.begin(), name.end(), '\\', '/');
        while (!name.empty() && name.back() == '/') {
            name.pop_back();
        }
        bool found = false;
        for (size_t i = 0; i < entries.size(); i++) {
            // The name itself, or anything inside it
            if (entries[i].path == name || entries[i].path.rfind(name + "/", 0) == 0) {
                wanted[i] = true;
                found = true;
            }
        }
        if (!found) {
            cout << "Not in the archive: " << name << "\n";
            return false;
        }
    }

    vector<FileStats> stats;
    int badFiles = 0, noCrcFiles = 0;
    try {
        for (size_t i = 0; i < entries.size(); i++) {
            if (!wanted[i]) {
                continue;
            }
            const ArchiveEntry& entry = entries[i];
            if (!keepGoing(report, i, entries.size(), entry.path)) {
                return false;
            }
            fs::path target = fs::path(outputFolder) / entry.path;

            if (entry.isFolder) {
                fs::create_directories(target);
                continue;
            }

            // Its folder may not exist yet if only this file was asked for
            fs::create_directories(target.parent_path());
            vector<Byte> data;
            auto start = Stats::now();
            string check = unpackAndCheck(in, entry, data);
            FileStats stat;
            stat.decompressMs = Stats::millisecondsSince(start);
            if (check == "damaged") {
                cout << "Archive is damaged: the data of " << entry.path
                     << " does not unpack correctly\n";
                return false;
            }
            if (check == "BAD") {
                // Never write wrong data; skip this file and go on
                cout << "CRC32 check FAILED, not written: " << entry.path << "\n";
                badFiles++;
                continue;
            }
            if (check == "none") {
                noCrcFiles++;
            }
            if (!FileManager::writeFile(target, data)) {
                cout << "Could not write: " << target.string() << "\n";
                return false;
            }
            stat.name = entry.path;
            stat.originalSize = entry.originalSize;
            stat.compressedSize = entry.compressedSize;
            stat.algorithm = entry.algorithm;
            stats.push_back(stat);
        }
    } catch (const fs::filesystem_error& error) {
        cout << "Could not create a folder: " << error.what() << "\n";
        return false;
    }
    showStats(report, stats);
    cout << stats.size() << " files extracted to " << outputFolder << "\n";
    if (noCrcFiles > 0) {
        cout << noCrcFiles << " files have no CRC32 (made before Week 8), not checked\n";
    }
    if (badFiles > 0) {
        cout << badFiles << " files failed the CRC32 check and were skipped\n";
        return false;
    }
    cout << "CRC32 check: all files ok\n";
    return true;
}

// ---------- Path safety ----------

bool Archive::isSafePath(const string& path) {
    if (path.empty() || path[0] == '/' || path.size() > 65535) {
        return false;
    }
    // "\" is a separator on Windows and ":" makes a drive letter like C:
    if (path.find_first_of(string("\\:\0", 3)) != string::npos) {
        return false;
    }
    // Check every part between the slashes
    size_t start = 0;
    while (start <= path.size()) {
        size_t end = path.find('/', start);
        if (end == string::npos) {
            end = path.size();
        }
        string part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..") {
            return false;
        }
        start = end + 1;
    }
    return true;
}
