#include "JobRunner.h"

#include <exception>
#include <iostream>
#include <sstream>

JobRunner::~JobRunner() {
    cancelWanted = true;
    if (worker.joinable()) {
        worker.join();
    }
}

void JobRunner::start(JobKind kind, function<bool(JobResult&, ArchiveReport&)> work) {
    if (busy()) {
        return;
    }
    finished = false;
    cancelWanted = false;
    current = JobProgress();
    output = JobResult();
    output.kind = kind;

    worker = thread([this, work]() {
        // The engine reports problems with cout. A window has no console,
        // so we catch that text here and show it in the window.
        ostringstream text;
        streambuf* oldBuffer = cout.rdbuf(text.rdbuf());

        ArchiveReport report;
        report.progress = [this](size_t done, size_t total, const string& name) {
            lock_guard<mutex> lock(progressLock);
            current.done = done;
            current.total = total;
            current.name = name;
            return !cancelWanted;
        };

        try {
            output.ok = work(output, report);
        } catch (const bad_alloc&) {
            text << "Not enough memory for this job\n";
        } catch (const exception& error) {
            text << "Something went wrong: " << error.what() << "\n";
        }

        cout.rdbuf(oldBuffer);
        output.stats = report.stats;
        output.messages = text.str();
        finished = true;
    });
}

void JobRunner::compress(const string& archivePath, const vector<string>& inputs,
                         Algorithm algorithm, int level) {
    start(JobKind::Compress, [=](JobResult&, ArchiveReport& report) {
        return Archive::create(archivePath, inputs, algorithm, level, &report);
    });
}

void JobRunner::extract(const string& archivePath, const string& outputFolder,
                        const vector<string>& only) {
    start(JobKind::Extract, [=](JobResult&, ArchiveReport& report) {
        return Archive::extract(archivePath, outputFolder, only, &report);
    });
}

void JobRunner::inspect(const string& archivePath) {
    start(JobKind::Inspect, [=](JobResult& result, ArchiveReport& report) {
        return Archive::list(archivePath, result.entries, &report);
    });
}

JobProgress JobRunner::progress() {
    lock_guard<mutex> lock(progressLock);
    return current;
}

bool JobRunner::takeResult(JobResult& result) {
    if (!busy() || !finished) {
        return false;
    }
    worker.join();
    cancelWanted = false;
    result = move(output);
    return true;
}
