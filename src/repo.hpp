// Git Quest - the repo model.
// A tiny in-memory imitation of git. Nothing here prints: every function
// returns a Result, and the caller decides what to show the player.

#pragma once

#include <map>
#include <string>
#include <vector>

// filename -> file contents
using FileMap = std::map<std::string, std::string>;

struct Commit {
    std::string id;                    // short fake hash, e.g. "a1f3"
    std::string message;
    std::vector<std::string> parents;  // 0 (first commit), 1, or 2 (merge)
    FileMap files;                     // full snapshot of every tracked file
};

struct Repo {
    bool initialized = false;
    FileMap workdir;                              // files on "disk"
    FileMap staged;                               // files picked by git add
    std::map<std::string, Commit> commits;        // id -> commit
    std::map<std::string, std::string> branches;  // name -> commit id
    std::string head = "main";                    // current branch name
    int commitCounter = 0;                        // makes fake IDs unique
};

// What every command gives back: did it work, and what to tell the player.
struct Result {
    bool ok;
    std::string message;
};

// --- Commands ---------------------------------------------------------
Result init(Repo& repo);
Result writeFile(Repo& repo, const std::string& name, const std::string& content);
Result add(Repo& repo, const std::string& name);  // name "." adds every change
Result commit(Repo& repo, const std::string& message);
Result log(const Repo& repo);
Result status(const Repo& repo);

// --- Helpers (also used by later parts) -------------------------------
std::string headCommitId(const Repo& repo);  // "" if no commits yet
FileMap headFiles(const Repo& repo);         // files in the HEAD commit
// True if a working-dir file has changes that `git add` would pick up.
bool hasUnstagedChange(const Repo& repo, const std::string& name);
