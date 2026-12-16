#ifndef SELFTEST_H
#define SELFTEST_H

#include <string>

// Compresses and extracts real files with the same functions the buttons
// call, and compares every byte. Uses 'folder' for its files (it must not
// exist yet) and prints what it does. Returns 0 if everything is fine.
int runSelfTest(const std::string& folder);

#endif
