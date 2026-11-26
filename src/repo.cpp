// Git Quest - the repo model. See repo.hpp for the overview.

#include "repo.hpp"

#include <cstdio>
#include <functional>

namespace {

const char* kNotARepo = "Not a git repository. Run `git init` first.";

// Builds a 4-hex-digit fake hash. Real git hashes the commit contents;
// we hash the message, parent and a counter, which is enough to look
// real and stay unique. Tries again on the (rare) collision.
std::string makeId(Repo& repo, const std::string& message, const std::string& parent) {
    while (true) {
        repo.commitCounter++;
        std::string seed = message + "|" + parent + "|" + std::to_string(repo.commitCounter);
        unsigned value = std::hash<std::string>{}(seed) & 0xFFFF;
        char buf[5];
        std::snprintf(buf, sizeof buf, "%04x", value);
        if (repo.commits.count(buf) == 0) {
            return buf;
        }
    }
}

// True if the file in the working dir differs from what git already knows
// about (the staged copy if there is one, otherwise the HEAD commit).
bool hasUnstagedChange(const Repo& repo, const FileMap& head, const std::string& name) {
    const std::string& current = repo.workdir.at(name);
    auto staged = repo.staged.find(name);
    if (staged != repo.staged.end()) {
        return staged->second != current;
    }
    auto committed = head.find(name);
    return committed == head.end() || committed->second != current;
}

}  // namespace

std::string headCommitId(const Repo& repo) {
    auto it = repo.branches.find(repo.head);
    return it == repo.branches.end() ? "" : it->second;
}

FileMap headFiles(const Repo& repo) {
    std::string id = headCommitId(repo);
    return id.empty() ? FileMap{} : repo.commits.at(id).files;
}

bool hasUnstagedChange(const Repo& repo, const std::string& name) {
    if (repo.workdir.count(name) == 0) {
        return false;
    }
    return hasUnstagedChange(repo, headFiles(repo), name);
}

Result init(Repo& repo) {
    if (repo.initialized) {
        return {false, "This folder is already a git repository."};
    }
    repo.initialized = true;
    return {true, "Initialized empty Git repository. You're on branch '" + repo.head + "'."};
}

// Files exist before git does, so this works without `git init`.
Result writeFile(Repo& repo, const std::string& name, const std::string& content) {
    if (name.empty()) {
        return {false, "Give the file a name, e.g. `edit hello.txt`."};
    }
    bool isNew = repo.workdir.count(name) == 0;
    repo.workdir[name] = content;
    return {true, (isNew ? "Created " : "Edited ") + name};
}

Result add(Repo& repo, const std::string& name) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    FileMap head = headFiles(repo);

    if (name == ".") {
        int count = 0;
        for (const auto& [file, content] : repo.workdir) {
            if (hasUnstagedChange(repo, head, file)) {
                repo.staged[file] = content;
                count++;
            }
        }
        if (count == 0) {
            return {false, "Nothing to add. Every file is already staged or committed."};
        }
        return {true, "Staged " + std::to_string(count) + " file(s)."};
    }

    if (repo.workdir.count(name) == 0) {
        return {false, "No file called '" + name + "'. Create it first with `edit " + name + "`."};
    }
    if (!hasUnstagedChange(repo, head, name)) {
        return {false, "'" + name + "' has no new changes to stage."};
    }
    repo.staged[name] = repo.workdir[name];
    return {true, "Staged " + name + ". It will be in your next commit."};
}

Result commit(Repo& repo, const std::string& message) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    if (message.empty()) {
        return {false, "A commit needs a message: git commit -m \"what you changed\""};
    }
    if (repo.staged.empty()) {
        return {false, "Nothing staged. Use `git add <file>` first."};
    }

    std::string parent = headCommitId(repo);
    Commit c;
    c.id = makeId(repo, message, parent);
    c.message = message;
    if (!parent.empty()) {
        c.parents.push_back(parent);
    }
    // New snapshot = previous snapshot with the staged files laid on top.
    c.files = headFiles(repo);
    for (const auto& [file, content] : repo.staged) {
        c.files[file] = content;
    }

    repo.commits[c.id] = c;
    repo.branches[repo.head] = c.id;  // the branch label moves forward
    repo.staged.clear();

    return {true, "[" + repo.head + " " + c.id + "] " + message};
}

// Walks back from HEAD along first parents, newest commit first.
Result log(const Repo& repo) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    std::string id = headCommitId(repo);
    if (id.empty()) {
        return {false, "No commits yet on '" + repo.head + "'. Make one with `git commit`."};
    }
    std::string out;
    while (!id.empty()) {
        const Commit& c = repo.commits.at(id);
        out += c.id + "  " + c.message;
        if (id == headCommitId(repo)) {
            out += "  (HEAD -> " + repo.head + ")";
        }
        out += "\n";
        id = c.parents.empty() ? "" : c.parents[0];
    }
    return {true, out};
}

Result status(const Repo& repo) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    FileMap head = headFiles(repo);
    std::string staged, unstaged, untracked;

    for (const auto& [file, content] : repo.staged) {
        staged += (head.count(file) ? "  modified:  " : "  new file:  ") + file + "\n";
    }
    for (const auto& [file, content] : repo.workdir) {
        if (!hasUnstagedChange(repo, head, file)) {
            continue;
        }
        if (head.count(file) || repo.staged.count(file)) {
            unstaged += "  modified:  " + file + "\n";
        } else {
            untracked += "  " + file + "\n";
        }
    }

    std::string out = "On branch " + repo.head + "\n";
    if (staged.empty() && unstaged.empty() && untracked.empty()) {
        return {true, out + "Nothing to commit, working tree clean.\n"};
    }
    if (!staged.empty()) {
        out += "Changes to be committed:\n" + staged;
    }
    if (!unstaged.empty()) {
        out += "Changes not staged for commit (use `git add`):\n" + unstaged;
    }
    if (!untracked.empty()) {
        out += "Untracked files (use `git add` to track):\n" + untracked;
    }
    return {true, out};
}
