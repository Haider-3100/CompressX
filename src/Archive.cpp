#include "Archive.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

namespace fs = std::filesystem;

static const char MAGIC[4] = {'C', 'M', 'P', 'X'};
static const uint8_t VERSION = 1;

// ---------- Saving and loading numbers ----------

// Save a number using 'size' bytes, smallest part first
static void putNumber(ofstream& file, uint64_t number, int size) {
    for (int i = 0; i < size; i++) {
        file.put(static_cast<char>((number >> (8 * i)) & 255));
    }
}

// Load a number of 'size' bytes. Returns false if the file ends too soon.
static bool getNumber(ifstream& file, uint64_t& number, int size) {
    number = 0;
    for (int i = 0; i < size; i++) {
        int byte = file.get();
        if (byte == EOF) {
            return false;
        }
        number |= static_cast<uint64_t>(byte) << (8 * i);
    }
    return true;
}

// ---------- UTF-8 paths ----------
// Archive paths are always UTF-8, so a name like "résumé.txt" works on every
// system. C++20 changed u8string() to return u8string, so handle both.

static string toUtf8(const fs::path& path) {
#ifdef __cpp_char8_t  // C++20 or newer
    u8string text = path.u8string();
    return string(text.begin(), text.end());
#else
    return path.u8string();
#endif
}

static fs::path fromUtf8(const string& text) {
#ifdef __cpp_char8_t  // C++20 or newer
    return fs::path(u8string(text.begin(), text.end()));
#else
    return fs::u8path(text);
#endif
}

// ---------- Finding the files to add ----------

// Something we are going to put in the archive
struct PendingEntry {
    fs::path diskPath;   // where it is on this computer
    string archivePath;  // its path inside the archive
    bool isFolder;
};

// The name an input gets in the archive: its last part.
// "docs/notes/" -> "notes", "." -> the name of the current folder
static string baseName(const fs::path& input) {
    fs::path full = fs::absolute(input).lexically_normal();
    if (full.filename().empty()) {  // it ended with a slash
        full = full.parent_path();
    }
    return toUtf8(full.filename());
}

// True if 'file' is the archive we are writing, so we don't pack it into itself
static bool isArchiveItself(const fs::path& file, const fs::path& archiveFull) {
    error_code error;
    return fs::weakly_canonical(file, error) == archiveFull;
}

// Adds everything inside 'folder' to 'entries' and calls itself for
// every sub-folder. Children are sorted by name, so the same folder
// always gives the same archive.
static bool collectFolder(const fs::path& folder, const string& archivePath,
                          const fs::path& archiveFull,
                          vector<PendingEntry>& entries) {
    vector<fs::path> children;
    error_code error;
    fs::directory_iterator it(folder, error);
    for (; !error && it != fs::directory_iterator(); it.increment(error)) {
        children.push_back(it->path());
    }
    if (error) {
        cout << "Could not read folder: " << toUtf8(folder) << "\n";
        return false;
    }
    sort(children.begin(), children.end());

    for (const fs::path& child : children) {
        string name = archivePath + "/" + toUtf8(child.filename());
        fs::file_status status = fs::symlink_status(child, error);

        if (fs::is_symlink(status)) {
            // Following links could loop forever, so leave them out
            cout << "Skipping link: " << toUtf8(child) << "\n";
        } else if (fs::is_directory(status)) {
            entries.push_back({child, name, true});
            if (!collectFolder(child, name, archiveFull, entries)) {
                return false;
            }
        } else if (fs::is_regular_file(status)) {
            if (!isArchiveItself(child, archiveFull)) {
                entries.push_back({child, name, false});
            }
        } else {
            cout << "Skipping (not a normal file): " << toUtf8(child) << "\n";
        }
    }
    return true;
}

// Writing failed half way: close and delete the broken archive
static bool giveUp(ofstream& file, const fs::path& archiveFile) {
    file.close();
    error_code error;
    fs::remove(archiveFile, error);
    return false;
}

// ---------- Create ----------

bool Archive::create(const string& archivePath, const vector<string>& inputs,
                     Algorithm algorithm) {
    fs::path archiveFile(archivePath);
    error_code error;
    fs::path archiveFull = fs::weakly_canonical(archiveFile, error);

    // Step 1: make the list of everything to add
    vector<PendingEntry> entries;
    for (const string& input : inputs) {
        fs::path inputPath(input);
        fs::file_status status = fs::status(inputPath, error);
        string name = baseName(inputPath);

        if (fs::is_directory(status)) {
            entries.push_back({inputPath, name, true});
            if (!collectFolder(inputPath, name, archiveFull, entries)) {
                return false;
            }
        } else if (fs::is_regular_file(status)) {
            entries.push_back({inputPath, name, false});
        } else {
            cout << "Not found: " << input << "\n";
            return false;
        }
    }

    // Step 2: check the names before writing anything
    set<string> seen;
    for (const PendingEntry& entry : entries) {
        if (!isSafePath(entry.archivePath)) {
            cout << "Cannot store this name in an archive: "
                 << entry.archivePath << "\n";
            return false;
        }
        if (!seen.insert(entry.archivePath).second) {
            cout << "Two inputs have the same name: " << entry.archivePath << "\n";
            return false;
        }
    }
    if (entries.size() > 4294967295u) {
        cout << "Too many files for one archive\n";
        return false;
    }

    // Step 3: write the header
    ofstream file(archiveFile, ios::binary);
    if (!file) {
        cout << "Could not create: " << archivePath << "\n";
        return false;
    }
    file.write(MAGIC, 4);
    putNumber(file, VERSION, 1);
    putNumber(file, 0, 1);  // flags
    putNumber(file, entries.size(), 4);

    // Step 4: compress and write every entry
    uint64_t totalOriginal = 0, totalCompressed = 0;
    int fileCount = 0;
    for (const PendingEntry& entry : entries) {
        vector<Byte> data, packed;
        Algorithm used = Algorithm::Stored;

        if (!entry.isFolder) {
            if (!FileManager::readFile(entry.diskPath, data)) {
                cout << "Could not read: " << toUtf8(entry.diskPath) << "\n";
                return giveUp(file, archiveFile);
            }
            used = algorithm;
            if (!Compressor::compress(used, data, packed)) {
                cout << "Could not compress: " << entry.archivePath << "\n";
                return giveUp(file, archiveFile);
            }
            // Never let a file get bigger; keep it as it is instead.
            // (Week 7 will try every algorithm and keep the best one.)
            if (used != Algorithm::Stored && packed.size() > data.size()) {
                used = Algorithm::Stored;
                packed = data;
            }
        }

        putNumber(file, entry.isFolder ? 1 : 0, 1);
        putNumber(file, static_cast<uint8_t>(used), 1);
        putNumber(file, entry.archivePath.size(), 2);
        file.write(entry.archivePath.data(), entry.archivePath.size());
        putNumber(file, data.size(), 8);
        putNumber(file, packed.size(), 8);
        putNumber(file, 0, 4);  // CRC32 goes here in Week 8
        if (!packed.empty()) {
            file.write(reinterpret_cast<const char*>(packed.data()), packed.size());
        }
        if (!file) {
            cout << "Could not write: " << archivePath << "\n";
            return giveUp(file, archiveFile);
        }

        if (entry.isFolder) {
            cout << "  added  " << entry.archivePath << "/\n";
        } else {
            cout << "  added  " << entry.archivePath << "  " << data.size()
                 << " -> " << packed.size() << " bytes (" << Compressor::name(used)
                 << ")\n";
            totalOriginal += data.size();
            totalCompressed += packed.size();
            fileCount++;
        }
    }

    file.close();
    if (!file) {
        cout << "Could not finish writing: " << archivePath << "\n";
        fs::remove(archiveFile, error);
        return false;
    }
    cout << fileCount << " files, " << totalOriginal << " bytes -> "
         << totalCompressed << " bytes of data\n";
    return true;
}

// ---------- List ----------

// Prints why the archive is broken and returns false
static bool damaged(uint64_t index, const string& reason) {
    cout << "Archive is damaged (entry " << index + 1 << "): " << reason << "\n";
    return false;
}

bool Archive::list(const string& archivePath, vector<ArchiveEntry>& entries) {
    entries.clear();
    fs::path archiveFile(archivePath);
    ifstream file(archiveFile, ios::binary);
    long long fileSize = FileManager::getFileSize(archiveFile);
    if (!file || fileSize < 0) {
        cout << "Could not open: " << archivePath << "\n";
        return false;
    }

    // Header
    char magic[4];
    if (!file.read(magic, 4) || !equal(magic, magic + 4, MAGIC)) {
        cout << "Not a CompressX archive: " << archivePath << "\n";
        return false;
    }
    uint64_t version, flags, count;
    if (!getNumber(file, version, 1) || !getNumber(file, flags, 1) ||
        !getNumber(file, count, 4)) {
        cout << "Archive is damaged: the header is cut off\n";
        return false;
    }
    if (version != VERSION || flags != 0) {
        cout << "This archive was made by a newer CompressX (version "
             << version << ")\n";
        return false;
    }

    // Entries. Every number is checked before we trust it.
    for (uint64_t i = 0; i < count; i++) {
        uint64_t type, algorithm, pathLength;
        if (!getNumber(file, type, 1) || !getNumber(file, algorithm, 1) ||
            !getNumber(file, pathLength, 2)) {
            return damaged(i, "the file ends too soon");
        }
        string path(pathLength, '\0');
        if (pathLength > 0 && !file.read(&path[0], pathLength)) {
            return damaged(i, "the file ends too soon");
        }
        uint64_t originalSize, compressedSize, crc;
        if (!getNumber(file, originalSize, 8) || !getNumber(file, compressedSize, 8) ||
            !getNumber(file, crc, 4)) {
            return damaged(i, "the file ends too soon");
        }

        ArchiveEntry entry;
        entry.path = path;
        entry.isFolder = type == 1;
        entry.algorithm = static_cast<Algorithm>(algorithm);
        entry.originalSize = originalSize;
        entry.compressedSize = compressedSize;
        entry.crc = static_cast<uint32_t>(crc);
        entry.dataOffset = static_cast<uint64_t>(file.tellg());

        if (type > 1) {
            return damaged(i, "unknown entry type");
        }
        if (!Compressor::isKnown(algorithm)) {
            return damaged(i, "unknown algorithm " + to_string(algorithm));
        }
        if (!isSafePath(path)) {
            return damaged(i, "unsafe path \"" + path + "\"");
        }
        if (entry.isFolder && (entry.algorithm != Algorithm::Stored ||
                               originalSize != 0 || compressedSize != 0)) {
            return damaged(i, "a folder cannot have data");
        }
        if (entry.algorithm == Algorithm::Stored && originalSize != compressedSize) {
            return damaged(i, "stored sizes do not match");
        }
        if (compressedSize > static_cast<uint64_t>(fileSize) - entry.dataOffset) {
            return damaged(i, "the data is cut off");
        }

        file.seekg(static_cast<streamoff>(compressedSize), ios::cur);
        entries.push_back(entry);
    }

    if (static_cast<long long>(file.tellg()) != fileSize) {
        cout << "Archive is damaged: extra bytes after the last entry\n";
        return false;
    }
    return true;
}

// ---------- Extract ----------

bool Archive::extract(const string& archivePath, const string& outputFolder,
                      const vector<string>& only) {
    // Check the whole archive before writing anything
    vector<ArchiveEntry> entries;
    if (!list(archivePath, entries)) {
        return false;
    }

    // Decide which entries to unpack
    vector<bool> wanted(entries.size(), only.empty());
    for (string name : only) {
        while (!name.empty() && name.back() == '/') {
            name.pop_back();
        }
        bool found = false;
        for (size_t i = 0; i < entries.size(); i++) {
            const string& path = entries[i].path;
            if (path == name || path.compare(0, name.size() + 1, name + "/") == 0) {
                wanted[i] = true;
                found = true;
            }
        }
        if (!found) {
            cout << "Not in the archive: " << name << "\n";
            return false;
        }
    }

    fs::path outFolder(outputFolder);
    error_code error;
    fs::create_directories(outFolder, error);
    if (error) {
        cout << "Could not create folder: " << outputFolder << "\n";
        return false;
    }

    ifstream file(fs::path(archivePath), ios::binary);
    int count = 0;
    for (size_t i = 0; i < entries.size(); i++) {
        if (!wanted[i]) {
            continue;
        }
        const ArchiveEntry& entry = entries[i];
        fs::path target = outFolder / fromUtf8(entry.path);

        if (entry.isFolder) {
            fs::create_directories(target, error);
            if (error) {
                cout << "Could not create folder: " << toUtf8(target) << "\n";
                return false;
            }
            continue;
        }

        // Its folder may not exist yet if only this file was asked for
        fs::create_directories(target.parent_path(), error);
        if (error) {
            cout << "Could not create folder: " << toUtf8(target.parent_path())
                 << "\n";
            return false;
        }

        vector<Byte> packed(entry.compressedSize), data;
        file.seekg(static_cast<streamoff>(entry.dataOffset));
        if (!packed.empty() &&
            !file.read(reinterpret_cast<char*>(packed.data()), packed.size())) {
            cout << "Could not read the data of: " << entry.path << "\n";
            return false;
        }
        if (!Compressor::decompress(entry.algorithm, packed, entry.originalSize,
                                    data)) {
            cout << "Archive is damaged: the data of " << entry.path
                 << " does not unpack correctly\n";
            return false;
        }
        if (!FileManager::writeFile(target, data)) {
            cout << "Could not write: " << toUtf8(target) << "\n";
            return false;
        }
        cout << "  extracted  " << entry.path << "\n";
        count++;
    }
    cout << count << " files extracted to " << outputFolder << "\n";
    return true;
}

// ---------- Path safety ----------

bool Archive::isSafePath(const string& path) {
    if (path.empty() || path.size() > 65535 || path[0] == '/') {
        return false;
    }
    // "\" is a separator on Windows and ":" makes a drive letter like C:
    if (path.find('\\') != string::npos || path.find(':') != string::npos ||
        path.find('\0') != string::npos) {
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
