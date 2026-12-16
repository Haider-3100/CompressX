#include "SelfTest.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <random>
#include <thread>

#include "App.h"

namespace fs = std::filesystem;

static int failures = 0;

static void check(bool good, const string& what) {
    cout << (good ? "ok    " : "FAIL  ") << what << endl;
    if (!good) {
        failures++;
    }
}

// The window calls update() every frame; here we do it in a loop
static void waitForJob(App& app) {
    while (app.jobs.busy()) {
        app.update();
        this_thread::sleep_for(chrono::milliseconds(1));
    }
}

static void writeText(const fs::path& path, const string& text) {
    FileManager::writeFile(path, vector<Byte>(text.begin(), text.end()));
}

// True if both folders have the same files and folders with the same bytes
static bool sameFolders(const fs::path& a, const fs::path& b) {
    size_t countA = 0, countB = 0;
    for (const auto& found : fs::recursive_directory_iterator(a)) {
        countA++;
        fs::path other = b / fs::relative(found.path(), a);
        if (found.is_directory() ? !fs::is_directory(other)
                                 : !FileManager::compareFiles(found.path(), other)) {
            cout << "      different: " << other.string() << endl;
            return false;
        }
    }
    for (const auto& found : fs::recursive_directory_iterator(b)) {
        (void)found;
        countB++;
    }
    return countA == countB;
}

static void makeSamples(const fs::path& folder) {
    fs::create_directories(folder / "deep" / "deeper");
    fs::create_directories(folder / "empty folder");
    writeText(folder / "empty.txt", "");
    writeText(folder / "one.txt", "x");
    writeText(folder / "repeated.bin", string(300000, 'A'));
    string text;
    for (int i = 0; i < 4000; i++) {
        text += "Line " + to_string(i) + " of a normal text file, with repeated words.\n";
    }
    writeText(folder / "deep" / "text.txt", text);
    // Random bytes cannot be compressed, so these must end up stored
    mt19937 random(12345);
    string noise;
    for (int i = 0; i < 200000; i++) {
        noise += char(random() & 255);
    }
    writeText(folder / "deep" / "deeper" / "random.bin", noise);
    writeText(folder / fs::path(L"résumé 日本.txt"), "unusual file name");
}

int runSelfTest(const string& folderName) {
    fs::path folder = fs::absolute(folderName);
    if (fs::exists(folder)) {
        cout << "Please give a folder that does not exist yet: " << folderName << endl;
        return 1;
    }
    fs::path samples = folder / "samples";
    makeSamples(samples);

    // Every method at every level: compress, list, extract, compare
    for (size_t method = 0; method < App::METHODS.size(); method++) {
        for (int level = 1; level <= 3; level++) {
            string name = App::METHODS[method] + to_string(level);
            App app;
            app.dropped({samples.string()});
            app.method = int(method);
            app.level = level;
            app.outputArchive = (folder / (name + ".cx")).string();
            app.clickCompress();
            waitForJob(app);
            bool good = app.error.empty() && app.compressResult.ok &&
                        app.compressResult.stats.size() == 6;

            app.dropped({app.outputArchive});
            waitForJob(app);
            good = good && app.entries.size() == 10;  // 6 files and 4 folders
            for (const ArchiveEntry& entry : app.entries) {
                good = good && entry.check == (entry.isFolder ? "-" : "ok");
            }
            app.outputFolder = (folder / (name + "_out")).string();
            app.clickExtract(false);
            waitForJob(app);
            good = good && app.error.empty() && app.extractResult.ok &&
                   sameFolders(samples, fs::path(app.outputFolder) / "samples");
            check(good, "round trip with " + name);
        }
    }

    // Extract one ticked file only
    App app;
    app.openArchive((folder / "auto2.cx").string());
    waitForJob(app);
    for (size_t i = 0; i < app.entries.size(); i++) {
        app.picked[i] = app.entries[i].path == "samples/deep/text.txt";
    }
    app.outputFolder = (folder / "ticked").string();
    app.clickExtract(true);
    waitForJob(app);
    check(app.extractResult.ok && app.extractResult.stats.size() == 1 &&
              FileManager::compareFiles(samples / "deep" / "text.txt",
                                        folder / "ticked/samples/deep/text.txt"),
          "extract one ticked file");

    // It must ask before it replaces something
    app.clickExtract(false);
    check(!app.question.empty() && !app.jobs.busy(), "asks before using a full folder");
    app.question.clear();

    // A damaged archive: change one byte of the stored random data
    vector<Byte> bytes;
    FileManager::readFile(folder / "store2.cx", bytes);
    bytes[bytes.size() / 2] ^= 1;
    FileManager::writeFile(folder / "damaged.cx", bytes);
    app.openArchive((folder / "damaged.cx").string());
    waitForJob(app);
    int bad = 0;
    for (const ArchiveEntry& entry : app.entries) {
        bad += entry.check == "BAD" ? 1 : 0;
    }
    check(bad == 1, "finds the damaged file");
    app.outputFolder = (folder / "damaged_out").string();
    app.clickExtract(false);
    waitForJob(app);
    check(!app.extractResult.ok && app.extractResult.stats.size() == 5,
          "extracts the other files, but not the damaged one");

    // Wrong input has to give a message
    app.openArchive((samples / "one.txt").string());
    waitForJob(app);
    check(app.error.find("Not a CompressX archive") != string::npos,
          "refuses a file that is not an archive");
    app.addItem((folder / "nothing here").string());
    check(!app.error.empty() && app.items.empty(), "refuses a path that does not exist");
    app.addItem((samples / "one.txt").string());
    app.outputArchive = (samples / "one.txt").string();
    app.clickCompress();
    check(!app.error.empty() && !app.jobs.busy(), "never replaces its own input");

    // Cancel before the first file: no archive may be left behind
    app.outputArchive = (folder / "cancelled.cx").string();
    app.items = {samples.string()};
    app.method = 0;
    app.level = 3;
    app.clickCompress();
    app.jobs.cancel();
    waitForJob(app);
    check(!app.compressResult.ok && !fs::exists(folder / "cancelled.cx"),
          "cancel leaves no archive");

    cout << (failures == 0 ? "All checks passed" : to_string(failures) + " checks FAILED")
         << endl;
    return failures == 0 ? 0 : 1;
}
