// Git Quest - remotes. See remote.hpp for the overview.

#include "remote.hpp"

#include <set>
#include <vector>

namespace {

const char* kNoRemote = "No remote yet. Connect one with `git remote add origin <url>`.";

// Copies every commit reachable from `tip` that `to` doesn't have yet.
// Returns how many were copied.
int copyCommits(const std::map<std::string, Commit>& from, std::map<std::string, Commit>& to,
                const std::string& tip) {
    int copied = 0;
    std::vector<std::string> stack = {tip};
    std::set<std::string> seen;
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (id.empty() || !seen.insert(id).second || to.count(id)) continue;
        const Commit& c = from.at(id);
        to[id] = c;
        copied++;
        for (const std::string& p : c.parents) stack.push_back(p);
    }
    return copied;
}

std::string plural(int n, const std::string& word) {
    return std::to_string(n) + " " + word + (n == 1 ? "" : "s");
}

}  // namespace

Result remoteAdd(Repo& repo, const std::string& name, const std::string& url) {
    if (!repo.initialized) {
        return {false, "Not a git repository. Run `git init` first."};
    }
    if (name != "origin") {
        return {false, "Git Quest only uses one remote, called `origin` (the usual name)."};
    }
    if (!repo.originUrl.empty()) {
        return {false, "origin is already set to " + repo.originUrl + "."};
    }
    if (!repo.server.exists) {
        return {false, "There's no server in this level."};
    }
    if (url != repo.server.url) {
        return {false, "Nothing found at '" + url + "'. This level's server is " +
                       repo.server.url};
    }
    repo.originUrl = url;
    return {true, "Added remote 'origin' -> " + url +
                  "\n'origin' is just a nickname, so you don't have to type the address."};
}

Result remoteList(const Repo& repo, bool verbose) {
    if (!repo.initialized) {
        return {false, "Not a git repository. Run `git init` first."};
    }
    if (repo.originUrl.empty()) {
        return {true, "(no remotes yet)"};
    }
    if (!verbose) return {true, "origin"};
    return {true, "origin  " + repo.originUrl + " (fetch)\norigin  " + repo.originUrl + " (push)"};
}

Result push(Repo& repo, const std::string& branchArg) {
    if (!repo.initialized) {
        return {false, "Not a git repository. Run `git init` first."};
    }
    if (repo.originUrl.empty()) return {false, kNoRemote};
    std::string branch = branchArg.empty() ? repo.head : branchArg;
    auto local = repo.branches.find(branch);
    if (local == repo.branches.end()) {
        return {false, "No local branch '" + branch + "' to push."};
    }
    std::string ours = local->second;

    auto onServer = repo.server.branches.find(branch);
    if (onServer != repo.server.branches.end()) {
        const std::string& theirs = onServer->second;
        if (theirs == ours) {
            repo.remoteBranches[branch] = ours;
            return {true, "Everything up to date - origin already has '" + branch + "' at " +
                          ours + "."};
        }
        // Safe only if the server's commit is already in our history.
        if (!repo.commits.count(theirs) || !isAncestor(repo, theirs, ours)) {
            return {false, "Rejected! origin's '" + branch + "' has commits you don't have yet.\n"
                           "Someone else pushed first. Run `git pull` to get their work, "
                           "then push again."};
        }
    }

    int sent = copyCommits(repo.commits, repo.server.commits, ours);
    std::string from = onServer == repo.server.branches.end() ? "(new branch)" : onServer->second;
    repo.server.branches[branch] = ours;
    repo.remoteBranches[branch] = ours;
    return {true, "Pushed '" + branch + "' to origin: " + from + " -> " + ours + " (" +
                  plural(sent, "commit") + " uploaded).\norigin/" + branch +
                  " now matches your " + branch + "."};
}

Result fetch(Repo& repo) {
    if (!repo.initialized) {
        return {false, "Not a git repository. Run `git init` first."};
    }
    if (repo.originUrl.empty()) return {false, kNoRemote};

    std::string report;
    for (const auto& [name, tip] : repo.server.branches) {
        int got = copyCommits(repo.server.commits, repo.commits, tip);
        auto known = repo.remoteBranches.find(name);
        if (known != repo.remoteBranches.end() && known->second == tip) continue;
        std::string from = known == repo.remoteBranches.end() ? "(new)" : known->second;
        report += "  origin/" + name + ": " + from + " -> " + tip + " (" +
                  plural(got, "new commit") + ")\n";
        repo.remoteBranches[name] = tip;
    }
    if (report.empty()) {
        return {true, "Fetched: nothing new on origin."};
    }
    return {true, "Fetched from origin:\n" + report +
                  "Your own branches didn't move. Use `git merge origin/<branch>` or "
                  "`git pull` to bring the changes in."};
}

Result pull(Repo& repo) {
    if (!repo.initialized) {
        return {false, "Not a git repository. Run `git init` first."};
    }
    if (repo.originUrl.empty()) return {false, kNoRemote};
    Result fetched = fetch(repo);
    if (!repo.remoteBranches.count(repo.head)) {
        return {false, "origin has no '" + repo.head + "' branch to pull from. "
                       "Push it first with `git push`."};
    }
    Result merged = merge(repo, "origin/" + repo.head);
    std::string fetchLine = fetched.message.find("nothing new") != std::string::npos
                                ? "Fetched: nothing new on origin."
                                : "Fetched new commits from origin.";
    if (!merged.ok && merged.message.find("up to date") != std::string::npos) {
        return {true, fetchLine + "\nAlready up to date."};
    }
    return {merged.ok, "git pull = git fetch + git merge origin/" + repo.head + "\n" + fetchLine +
                           "\n" + merged.message};
}

Result clone(Repo& repo, const std::string& url) {
    if (repo.initialized) {
        return {false, "This folder is already a git repository. Clone into an empty folder."};
    }
    if (!repo.server.exists || url != repo.server.url) {
        std::string where = repo.server.exists ? " This level's server is " + repo.server.url : "";
        return {false, "Nothing found at '" + url + "'." + where};
    }
    repo.initialized = true;
    repo.originUrl = url;
    for (const auto& [name, tip] : repo.server.branches) {
        copyCommits(repo.server.commits, repo.commits, tip);
        repo.remoteBranches[name] = tip;
    }
    auto main = repo.server.branches.find("main");
    if (main == repo.server.branches.end()) {
        return {true, "Cloned " + url + " - it's empty, so there are no files yet."};
    }
    repo.branches["main"] = main->second;
    repo.head = "main";
    for (const auto& [file, content] : repo.commits.at(main->second).files) {
        repo.workdir[file] = content;
    }
    return {true, "Cloned " + url + ": " + plural(static_cast<int>(repo.commits.size()), "commit") +
                  ", now on 'main'.\nClone also set up 'origin' for you, pointing back to the "
                  "server."};
}
