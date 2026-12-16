#ifndef JOBRUNNER_H
#define JOBRUNNER_H

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "Archive.h"

using namespace std;

enum class JobKind { Compress, Extract, Inspect };

// What a job gives back when it is done
struct JobResult {
    JobKind kind = JobKind::Compress;
    bool ok = false;
    string messages;               // everything the engine printed
    vector<FileStats> stats;       // for Compress and Extract
    vector<ArchiveEntry> entries;  // for Inspect
};

struct JobProgress {
    size_t done = 0;
    size_t total = 0;
    string name;  // the file it is working on
};

// Runs one job at a time on a second thread, so the window never freezes.
// The window asks takeResult() every frame if the job is done.
class JobRunner {
public:
    ~JobRunner();

    bool busy() const { return worker.joinable(); }
    bool cancelling() const { return cancelWanted; }

    void compress(const string& archivePath, const vector<string>& inputs,
                  Algorithm algorithm, int level);
    void extract(const string& archivePath, const string& outputFolder,
                 const vector<string>& only);
    void inspect(const string& archivePath);

    // Stops before the next file (the current file is finished first)
    void cancel() { cancelWanted = true; }

    JobProgress progress();

    // True once, when the job has ended. Then 'result' is filled.
    bool takeResult(JobResult& result);

private:
    void start(JobKind kind, function<bool(JobResult&, ArchiveReport&)> work);

    thread worker;
    atomic<bool> finished{false};
    atomic<bool> cancelWanted{false};
    mutex progressLock;  // both threads use 'current'
    JobProgress current;
    JobResult output;    // only the worker touches this until 'finished'
};

#endif
