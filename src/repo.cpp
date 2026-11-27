// Git Quest - the repo model. See repo.hpp for the overview.

#include "repo.hpp"

#include <cctype>
#include <cstdio>
#include <functional>
#include <optional>
#include <set>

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
        // Also avoid IDs on the server, so fetched commits never clash.
        if (repo.commits.count(buf) == 0 && repo.server.commits.count(buf) == 0) {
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
        if (c.parents.size() == 2) {
            out += "  [merge of " + c.parents[0] + " + " + c.parents[1] + "]";
        }
        std::string label = branchLabel(repo, id);
        if (!label.empty()) {
            out += "  " + label;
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

// --- Branches -----------------------------------------------------------

namespace {

// Git allows lots of names; we keep it simple: letters, digits, - _ . /
bool validBranchName(const std::string& name) {
    if (name.empty() || name[0] == '-' || name[0] == '.' || name == "HEAD") {
        return false;
    }
    for (char ch : name) {
        bool ok = std::isalnum(static_cast<unsigned char>(ch)) || ch == '-' || ch == '_' ||
                  ch == '.' || ch == '/';
        if (!ok) return false;
    }
    return true;
}

// Error message if loading `newFiles` would overwrite an untracked file
// (one git isn't tracking yet, so it has no saved copy). "" if safe.
std::string untrackedInTheWay(const Repo& repo, const FileMap& newFiles) {
    FileMap oldFiles = headFiles(repo);
    for (const auto& [file, content] : newFiles) {
        if (repo.workdir.count(file) && !oldFiles.count(file)) {
            return "Untracked file '" + file + "' would be overwritten. Add and commit it, "
                   "or rename it, first.";
        }
    }
    return "";
}

// Swaps the tracked files in the working dir for `newFiles`. Untracked
// files stay put. Call before moving HEAD (it reads the old HEAD).
void loadFiles(Repo& repo, const FileMap& newFiles) {
    for (const auto& [file, content] : headFiles(repo)) {
        repo.workdir.erase(file);
    }
    for (const auto& [file, content] : newFiles) {
        repo.workdir[file] = content;
    }
}

}  // namespace

bool hasUncommittedChanges(const Repo& repo) {
    if (!repo.staged.empty()) {
        return true;
    }
    FileMap head = headFiles(repo);
    for (const auto& [file, content] : head) {
        auto it = repo.workdir.find(file);
        if (it == repo.workdir.end() || it->second != content) {
            return true;
        }
    }
    return false;
}

bool isAncestor(const Repo& repo, const std::string& ancestor, const std::string& descendant) {
    // Walk every parent (merge commits have two) looking for `ancestor`.
    std::vector<std::string> toVisit = {descendant};
    std::set<std::string> seen;
    while (!toVisit.empty()) {
        std::string id = toVisit.back();
        toVisit.pop_back();
        if (id == ancestor) return true;
        if (id.empty() || !seen.insert(id).second) continue;
        for (const std::string& p : repo.commits.at(id).parents) {
            toVisit.push_back(p);
        }
    }
    return false;
}

std::vector<std::string> branchesAt(const Repo& repo, const std::string& commitId) {
    std::vector<std::string> names;
    for (const auto& [name, id] : repo.branches) {
        if (id != commitId) continue;
        if (name == repo.head) {
            names.insert(names.begin(), name);
        } else {
            names.push_back(name);
        }
    }
    return names;
}

std::string branchLabel(const Repo& repo, const std::string& commitId) {
    std::vector<std::string> names = branchesAt(repo, commitId);
    for (const auto& [name, id] : repo.remoteBranches) {
        if (id == commitId) names.push_back("origin/" + name);
    }
    if (names.empty()) return "";
    std::string out = "(";
    for (size_t i = 0; i < names.size(); i++) {
        if (i > 0) out += ", ";
        if (names[i] == repo.head) out += "HEAD -> ";
        out += names[i];
    }
    return out + ")";
}

std::string resolveBranch(const Repo& repo, const std::string& name) {
    auto local = repo.branches.find(name);
    if (local != repo.branches.end()) return local->second;
    const std::string prefix = "origin/";
    if (name.compare(0, prefix.size(), prefix) == 0) {
        auto remote = repo.remoteBranches.find(name.substr(prefix.size()));
        if (remote != repo.remoteBranches.end()) return remote->second;
    }
    return "";
}

Result createBranch(Repo& repo, const std::string& name) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    if (!validBranchName(name)) {
        return {false, "'" + name + "' isn't a good branch name. Use letters, numbers, - or _."};
    }
    if (repo.branches.count(name)) {
        return {false, "A branch named '" + name + "' already exists."};
    }
    std::string tip = headCommitId(repo);
    if (tip.empty()) {
        return {false, "Make a commit first - a branch is a label that points at a commit."};
    }
    repo.branches[name] = tip;
    return {true, "Created branch '" + name + "' at " + tip +
                  ". You're still on '" + repo.head + "' - use `git switch " + name + "` to move."};
}

Result listBranches(const Repo& repo) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    if (repo.branches.empty()) {
        return {true, "* " + repo.head + "  (no commits yet)\n"};
    }
    std::string out;
    for (const auto& [name, id] : repo.branches) {
        out += (name == repo.head ? "* " : "  ") + name + "  " + id + "\n";
    }
    return {true, out};
}

Result switchBranch(Repo& repo, const std::string& name) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    if (name == repo.head) {
        return {false, "Already on '" + name + "'."};
    }
    auto target = repo.branches.find(name);
    if (target == repo.branches.end()) {
        if (repo.commits.count(name)) {
            return {false, "That's a commit ID. In this game you can only switch to branches."};
        }
        return {false, "No branch named '" + name + "'. Create it with `git branch " + name + "`."};
    }

    // Same commit: only the HEAD label moves, so uncommitted work is safe.
    if (target->second == headCommitId(repo)) {
        repo.head = name;
        return {true, "Switched to branch '" + name + "'."};
    }
    if (hasUncommittedChanges(repo)) {
        return {false, "You have uncommitted changes. Commit them first so they aren't lost "
                       "when the files change."};
    }

    std::string blocked = untrackedInTheWay(repo, repo.commits.at(target->second).files);
    if (!blocked.empty()) return {false, blocked};
    loadFiles(repo, repo.commits.at(target->second).files);
    repo.head = name;
    return {true, "Switched to branch '" + name + "'. Your files now match " + target->second + "."};
}

// --- Merge (Part 6) -------------------------------------------------------

std::string mergeBase(const Repo& repo, const std::string& a, const std::string& b) {
    // Every ancestor of `a`...
    std::set<std::string> fromA;
    std::vector<std::string> stack = {a};
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (!fromA.insert(id).second) continue;
        for (const std::string& p : repo.commits.at(id).parents) stack.push_back(p);
    }
    // ...then search back from `b`, nearest first, for one of them.
    std::vector<std::string> queue = {b};
    std::set<std::string> seen;
    for (size_t i = 0; i < queue.size(); i++) {
        const std::string& id = queue[i];
        if (fromA.count(id)) return id;
        if (!seen.insert(id).second) continue;
        for (const std::string& p : repo.commits.at(id).parents) queue.push_back(p);
    }
    return "";
}

namespace {

// Three-way merge of file snapshots. For each file: if only one side
// changed it since `base`, take that side. If both changed it the same
// way, fine. If both changed it differently, that's a conflict.
FileMap mergeFiles(const FileMap& base, const FileMap& ours, const FileMap& theirs,
                   std::vector<std::string>& conflicts) {
    auto get = [](const FileMap& m, const std::string& f) -> std::optional<std::string> {
        auto it = m.find(f);
        if (it == m.end()) return std::nullopt;
        return it->second;
    };
    std::set<std::string> names;
    for (const FileMap* m : {&base, &ours, &theirs}) {
        for (const auto& entry : *m) names.insert(entry.first);
    }
    FileMap result;
    for (const std::string& f : names) {
        auto b = get(base, f), o = get(ours, f), t = get(theirs, f);
        std::optional<std::string> pick;
        if (o == t || t == b) {
            pick = o;  // same on both sides, or only we changed it
        } else if (o == b) {
            pick = t;  // only they changed it
        } else {
            conflicts.push_back(f);
            continue;
        }
        if (pick) result[f] = *pick;
    }
    return result;
}

}  // namespace

Result merge(Repo& repo, const std::string& branch, const std::string& message) {
    if (!repo.initialized) {
        return {false, kNotARepo};
    }
    std::string ours = headCommitId(repo);
    if (ours.empty()) {
        return {false, "Make a commit first - there's nothing to merge into yet."};
    }
    std::string theirs = resolveBranch(repo, branch);
    if (theirs.empty()) {
        return {false, "No branch named '" + branch + "'. See your branches with `git branch`."};
    }
    if (branch == repo.head) {
        return {false, "You're on '" + branch + "'. Switch to the branch you want to merge INTO, "
                       "then merge '" + branch + "'."};
    }
    if (hasUncommittedChanges(repo)) {
        return {false, "You have uncommitted changes. Commit them before merging."};
    }

    if (isAncestor(repo, theirs, ours)) {
        return {false, "Already up to date: '" + repo.head + "' already has everything from '" +
                       branch + "'."};
    }

    // Fast-forward: we're just behind, so slide our label up to theirs.
    if (isAncestor(repo, ours, theirs)) {
        const FileMap& files = repo.commits.at(theirs).files;
        std::string blocked = untrackedInTheWay(repo, files);
        if (!blocked.empty()) return {false, blocked};
        loadFiles(repo, files);
        repo.branches[repo.head] = theirs;
        return {true, "Fast-forward! '" + repo.head + "' was just behind '" + branch +
                      "', so its label slid forward from " + ours + " to " + theirs +
                      ".\nNo merge commit needed."};
    }

    // Real merge: both sides have new commits since they split.
    std::string base = mergeBase(repo, ours, theirs);
    FileMap baseFiles = base.empty() ? FileMap{} : repo.commits.at(base).files;
    std::vector<std::string> conflicts;
    FileMap merged = mergeFiles(baseFiles, repo.commits.at(ours).files,
                                repo.commits.at(theirs).files, conflicts);
    if (!conflicts.empty()) {
        std::string list;
        for (const std::string& f : conflicts) list += (list.empty() ? "" : ", ") + f;
        return {false, "Merge conflict: both branches changed " + list + " in different ways.\n"
                       "Git Quest can't fix conflicts yet - nothing was changed. Try branches "
                       "that edit different files."};
    }
    std::string blocked = untrackedInTheWay(repo, merged);
    if (!blocked.empty()) return {false, blocked};

    Commit c;
    bool remote = repo.branches.count(branch) == 0;
    c.message = !message.empty() ? message
                : remote         ? "Merge remote-tracking branch '" + branch + "'"
                                 : "Merge branch '" + branch + "'";
    c.id = makeId(repo, c.message, ours + theirs);
    c.parents = {ours, theirs};
    c.files = merged;
    loadFiles(repo, merged);
    repo.commits[c.id] = c;
    repo.branches[repo.head] = c.id;
    return {true, "Merged '" + branch + "' into '" + repo.head + "' with a new merge commit " +
                  c.id + ".\nIt has TWO parents: " + ours + " (" + repo.head + ") and " + theirs +
                  " (" + branch + ")."};
}
