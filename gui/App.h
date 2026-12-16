#ifndef APP_H
#define APP_H

#include <functional>
#include <string>
#include <vector>

#include "JobRunner.h"

using namespace std;

// A Windows "choose a file" box the window should open after this frame
enum class Dialog { None, AddFiles, AddFolder, SaveArchive, OpenArchive, OutputFolder };

enum class Tab { None, Compress, Extract };

// Everything the window remembers, and what its buttons do.
// There is no drawing in here, so --selftest can use it without a window.
class App {
public:
    JobRunner jobs;

    // Compress tab
    vector<string> items;   // files and folders to put in the archive
    string typedPath;       // the "type or paste a path" box
    int method = 0;         // position in METHODS
    int level = DEFAULT_LEVEL;
    string outputArchive;
    JobResult compressResult;
    bool hasCompressResult = false;
    string compressedTo;    // the archive that result belongs to

    // Extract tab
    string archivePath;
    string listedArchive;   // the archive 'entries' belongs to
    vector<ArchiveEntry> entries;
    vector<char> picked;    // 1 = ticked, one for every entry
    string outputFolder;
    JobResult extractResult;
    bool hasExtractResult = false;
    string extractedTo;

    string error;           // shown in red until the next action
    Dialog dialog = Dialog::None;
    Tab switchTo = Tab::None;

    // A yes/no question (for example "replace this file?")
    string question;
    function<void()> onYes;

    static const vector<string> METHODS;

    // What the buttons do
    void addItem(string path);
    void removeItem(size_t index);
    void clickCompress();
    void openArchive(string path);
    void clickExtract(bool onlyPicked);

    // Files or folders were dropped on the window
    void dropped(const vector<string>& paths);

    // Call every frame: picks up the result of a finished job
    void update();

private:
    string suggestedArchive;  // what we filled in, so we know if the user changed it
    string suggestedFolder;
};

#endif
