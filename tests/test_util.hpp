// Git Quest - tiny test helpers shared by all test files.
// Each test is a function that uses assert; RUN calls it and prints PASS.
// If an assert fails, the program stops and names the failing line.

#pragma once

#include <cassert>
#include <iostream>
#include <string>

#define RUN(test)                              \
    do {                                       \
        test();                                \
        std::cout << "  PASS  " #test "\n";    \
        passed++;                              \
    } while (0)

inline bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Each test file has one of these; test_main.cpp calls them all.
int runRepoTests();
int runBranchTests();
int runMergeTests();
int runRebaseTests();
int runRemoteTests();
int runCommandTests();
int runRenderTests();
int runInputTests();
int runGameTests();
