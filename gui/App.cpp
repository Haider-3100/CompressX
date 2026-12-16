#include "App.h"

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

const vector<string> App::METHODS = {"auto", "store", "rle", "huffman", "lz77", "hybrid"};

// "Copy as path" in Windows puts quotes around the path. Remove them,
// and spaces at the ends too.
static string cleanPath(const string& path) {
    size_t first = path.find_first_not_of(" \t\r\n\"");
    if (first == string::npos) {
        return "";
    }
    size_t last = path.find_last_not_of(" \t\r\n\"");
    return path.substr(first, last - first + 1);
}

static bool isArchiveName(const string& path) {
    string extension = fs::path(path).extension().string();
    return extension == ".cx" || extension == ".CX";
}

// ---------- Compress ----------

void App::addItem(string path) {
    error.clear();
    path = cleanPath(path);
    if (path.empty()) {
        return;
    }
    error_code problem;
    if (!fs::exists(path, problem)) {
        error = "Not found: " + path;
        return;
    }
    // Full path without a slash at the end, so "docs\" and "docs" are the same
    fs::path full = fs::absolute(path).lexically_normal();
    if (full.filename().empty() && full != full.root_path()) {
        full = full.parent_path();
    }
    full.make_preferred();
    if (find(items.begin(), items.end(), full.string()) != items.end()) {
        return;  // already in the list
    }
    items.push_back(full.string());

    // Suggest a name next to the first item, unless the user typed one
    if (outputArchive.empty() || outputArchive == suggestedArchive) {
        fs::path first = items[0];
        string name = fs::is_directory(first, problem) ? first.filename().string()
                                                       : first.stem().string();
        if (name.empty()) {
            name = "archive";  // a whole drive has no name
        }
        suggestedArchive = (first.parent_path() / (name + ".cx")).string();
        outputArchive = suggestedArchive;
    }
}

void App::removeItem(size_t index) {
    items.erase(items.begin() + index);
    if (items.empty() && outputArchive == suggestedArchive) {
        outputArchive.clear();
    }
}

void App::clickCompress() {
    error.clear();
    if (jobs.busy()) {
        return;
    }
    string target = cleanPath(outputArchive);
    if (items.empty()) {
        error = "Add at least one file or folder first";
        return;
    }
    if (target.empty()) {
        error = "Choose where to save the archive";
        return;
    }
    if (fs::path(target).extension().empty()) {
        target += ".cx";
    }
    target = fs::absolute(target).lexically_normal().string();
    outputArchive = target;

    error_code problem;
    if (fs::is_directory(target, problem)) {
        error = "This is a folder, please add a file name: " + target;
        return;
    }
    if (!fs::is_directory(fs::path(target).parent_path(), problem)) {
        error = "This folder does not exist: " + fs::path(target).parent_path().string();
        return;
    }
    // Saving over one of the inputs would destroy it
    for (const string& item : items) {
        if (fs::equivalent(item, target, problem)) {
            error = "The archive cannot replace a file you are compressing";
            return;
        }
    }

    Algorithm algorithm = Algorithm::Auto;
    Compressor::fromName(METHODS[method], algorithm);
    vector<string> inputs = items;
    int chosenLevel = level;
    auto go = [this, target, inputs, algorithm, chosenLevel]() {
        hasCompressResult = false;
        compressedTo = target;
        jobs.compress(target, inputs, algorithm, chosenLevel);
    };
    if (fs::exists(target, problem)) {
        question = "This file already exists. Replace it?\n" + target;
        onYes = go;
    } else {
        go();
    }
}

// ---------- Extract ----------

void App::openArchive(string path) {
    error.clear();
    if (jobs.busy()) {
        return;
    }
    path = cleanPath(path);
    if (path.empty()) {
        error = "Choose an archive first";
        return;
    }
    path = fs::absolute(path).lexically_normal().string();
    archivePath = path;
    listedArchive.clear();
    entries.clear();
    picked.clear();
    hasExtractResult = false;
    if (outputFolder.empty() || outputFolder == suggestedFolder) {
        fs::path archive = path;
        suggestedFolder =
            (archive.parent_path() / (archive.stem().string() + "_extracted")).string();
        outputFolder = suggestedFolder;
    }
    jobs.inspect(path);
}

void App::clickExtract(bool onlyPicked) {
    error.clear();
    if (jobs.busy()) {
        return;
    }
    string archive = cleanPath(archivePath);
    string folder = cleanPath(outputFolder);
    if (archive.empty()) {
        error = "Choose an archive first";
        return;
    }
    if (folder.empty()) {
        error = "Choose where to put the files";
        return;
    }
    vector<string> only;
    if (onlyPicked) {
        for (size_t i = 0; i < entries.size(); i++) {
            if (picked[i]) {
                only.push_back(entries[i].path);
            }
        }
        if (only.empty()) {  // an empty list would mean "everything"
            error = "Tick at least one file in the list";
            return;
        }
    }
    folder = fs::absolute(folder).lexically_normal().string();

    auto go = [this, archive, folder, only]() {
        hasExtractResult = false;
        extractedTo = folder;
        jobs.extract(archive, folder, only);
    };
    error_code problem;
    if (fs::is_directory(folder, problem) && !fs::is_empty(folder, problem)) {
        question = "This folder is not empty. Files with the same name will be replaced.\n" +
                   folder;
        onYes = go;
    } else {
        go();
    }
}

// ---------- Both ----------

void App::dropped(const vector<string>& paths) {
    if (jobs.busy()) {
        error = "Please wait until the current job is done";
        return;
    }
    if (paths.size() == 1 && isArchiveName(paths[0])) {
        switchTo = Tab::Extract;
        openArchive(paths[0]);
        return;
    }
    switchTo = Tab::Compress;
    for (const string& path : paths) {
        addItem(path);
    }
}

void App::update() {
    JobResult result;
    if (!jobs.takeResult(result)) {
        return;
    }
    if (result.kind == JobKind::Compress) {
        compressResult = result;
        hasCompressResult = true;
    } else if (result.kind == JobKind::Extract) {
        extractResult = result;
        hasExtractResult = true;
    } else if (result.ok) {
        listedArchive = archivePath;
        entries = result.entries;
        picked.assign(entries.size(), 0);
    } else {
        error = result.messages;
    }
}
