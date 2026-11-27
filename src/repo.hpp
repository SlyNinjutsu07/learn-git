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

// A repository on a server, like one on GitHub. Servers keep only commits
// and branches - nobody edits files there, so no working dir or HEAD.
struct Server {
    bool exists = false;                          // does this level have one?
    std::string url;                              // address used to reach it
    std::map<std::string, Commit> commits;
    std::map<std::string, std::string> branches;  // name -> commit id
};

struct Repo {
    bool initialized = false;
    FileMap workdir;                              // files on "disk"
    FileMap staged;                               // files picked by git add
    std::map<std::string, Commit> commits;        // id -> commit
    std::map<std::string, std::string> branches;  // name -> commit id
    std::string head = "main";                    // current branch name
    int commitCounter = 0;                        // makes fake IDs unique

    // Remotes (Part 7). The server isn't really "inside" your repo - it's
    // kept here so commands can reach it. Your repo only knows about it
    // once `originUrl` is set (by `git remote add` or `git clone`).
    Server server;
    std::string originUrl;                              // "" = no remote yet
    std::map<std::string, std::string> remoteBranches;  // "main" = origin/main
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

// Branches (Part 5)
Result createBranch(Repo& repo, const std::string& name);
Result listBranches(const Repo& repo);
Result switchBranch(Repo& repo, const std::string& name);

// Merge (Part 6): brings `branch` into the current branch. `branch` may
// be a remote-tracking branch like "origin/main". An empty message uses
// git's default "Merge branch '<branch>'".
Result merge(Repo& repo, const std::string& branch, const std::string& message = "");

// Rebase (Part 8): replays the current branch's own commits on top of
// `onto` (a branch name, or e.g. "origin/main"). Each replayed commit is
// a NEW commit with a new ID; the old ones are left behind.
Result rebase(Repo& repo, const std::string& onto);

// --- Helpers (also used by later parts) -------------------------------
std::string headCommitId(const Repo& repo);  // "" if no commits yet
FileMap headFiles(const Repo& repo);         // files in the HEAD commit
// True if a working-dir file has changes that `git add` would pick up.
bool hasUnstagedChange(const Repo& repo, const std::string& name);
// True if anything is staged or a tracked file was edited since HEAD.
bool hasUncommittedChanges(const Repo& repo);
// True if `ancestor` is `descendant` or can be reached by following parents.
bool isAncestor(const Repo& repo, const std::string& ancestor, const std::string& descendant);
// The nearest commit both `a` and `b` came from ("" if none).
std::string mergeBase(const Repo& repo, const std::string& a, const std::string& b);
// Finds a branch by name: a local one ("main") or a remote-tracking one
// ("origin/main"). Returns the commit id, or "" if there's no such branch.
std::string resolveBranch(const Repo& repo, const std::string& name);
// Names of the branches pointing at a commit, current branch first.
std::vector<std::string> branchesAt(const Repo& repo, const std::string& commitId);
// e.g. "(HEAD -> main, feature, origin/main)", or "" if none point here.
std::string branchLabel(const Repo& repo, const std::string& commitId);
