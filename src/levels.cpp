// Git Quest - level definitions. See levels.hpp for the overview.

#include "levels.hpp"

#include <set>

#include "remote.hpp"

namespace {

Level levelInit() {
    Level l;
    l.title = "Init";
    l.goal = "Turn this folder into a git repository, then check its status.";
    l.hints = {
        "Every git project starts with one command that creates the repository.",
        "Type `git init` to create it.",
        "Then type `git status` to ask git what it sees.",
    };
    l.lesson = "`git init` creates a repository: the place git keeps your history.\n"
               "`git status` is the command you'll use most - it tells you what's going on.";
    l.setup = [](Repo&) {};  // starts as a plain folder
    l.isComplete = [](const Repo& repo, const std::string& last) {
        return repo.initialized && last == "git status";
    };
    return l;
}

Level levelFirstCommit() {
    Level l;
    l.title = "First commit";
    l.goal = "Make your first commit: create a file, stage it, then commit it.";
    l.hints = {
        "Files travel: working dir -> staging area -> history.",
        "Create a file with `edit hello.txt`.",
        "Stage it with `git add hello.txt` (it turns green).",
        "Save it with `git commit -m \"my first commit\"`.",
    };
    l.lesson = "A commit is a saved snapshot of your files.\n"
               "`git add` picks what goes in, `git commit` saves it with a message.";
    l.setup = [](Repo& repo) { init(repo); };
    l.isComplete = [](const Repo& repo, const std::string&) {
        return !repo.commits.empty();
    };
    return l;
}

Level levelHistory() {
    Level l;
    l.title = "History";
    l.goal = "Make 2 more commits (3 in total), then view the history with `git log`.";
    l.liveGoal = [](const Repo& repo) -> std::string {
        const size_t target = 3;
        size_t made = repo.commits.size();
        if (made >= target) {
            return "All 3 commits made! Now view the history with `git log`.";
        }
        size_t left = target - made;
        return "Make " + std::to_string(left) + " more commit" + (left == 1 ? "" : "s") +
               " (" + std::to_string(made) + "/3 so far), then view the history with `git log`.";
    };
    l.hints = {
        "Edit a file again (`edit readme.txt`) - that's a new change to commit.",
        "Each commit needs `git add` first, then `git commit -m \"...\"`.",
        "Once the history shows 3 commits, type `git log`.",
    };
    l.lesson = "Each commit points back to the one before it, forming a chain.\n"
               "`git log` walks that chain, newest first. The IDs let you name any commit.";
    l.setup = [](Repo& repo) {
        init(repo);
        writeFile(repo, "readme.txt", "My project\n");
        add(repo, "readme.txt");
        commit(repo, "Add readme");
    };
    l.isComplete = [](const Repo& repo, const std::string& last) {
        return repo.commits.size() >= 3 && last == "git log";
    };
    return l;
}

// Level 4 helpers: has `branch` got a commit that `other` doesn't?
bool hasOwnCommit(const Repo& repo, const std::string& branch, const std::string& other) {
    auto a = repo.branches.find(branch);
    auto b = repo.branches.find(other);
    if (a == repo.branches.end() || b == repo.branches.end()) return false;
    return !isAncestor(repo, a->second, b->second);
}

Level levelBranches() {
    Level l;
    l.title = "Branches";
    l.goal = "Make a branch called `feature`, commit on it, then switch back to `main` "
             "and commit there too.";
    l.hints = {
        "A branch is a label pointing at a commit. Make one with `git branch feature`.",
        "Move onto it with `git switch feature` (`git checkout feature` works too).",
        "Shortcut: `git switch -c feature` creates the branch AND switches to it.",
        "Commit as usual (edit, add, commit), then `git switch main` and commit again.",
    };
    l.lesson = "A branch is just a label that points at a commit. A commit only moves the\n"
               "branch you're on (HEAD), so `feature` and `main` grow apart: the history forks.";
    l.setup = [](Repo& repo) {
        init(repo);
        writeFile(repo, "readme.txt", "My project\n");
        add(repo, "readme.txt");
        commit(repo, "Add readme");
        writeFile(repo, "app.txt", "version 1\n");
        add(repo, "app.txt");
        commit(repo, "Start the app");
    };
    l.liveGoal = [](const Repo& repo) -> std::string {
        bool featureExists = repo.branches.count("feature") > 0;
        bool featureDone = hasOwnCommit(repo, "feature", "main");
        bool mainDone = hasOwnCommit(repo, "main", "feature");
        if (!featureExists) return "Step 1/4: make a branch called `feature`.";
        if (!featureDone && repo.head != "feature") return "Step 2/4: switch to `feature`.";
        if (!featureDone) return "Step 3/4: make a commit on `feature`.";
        if (repo.head != "main") return "Step 4/4: switch back to `main` and commit there.";
        if (!mainDone) return "Step 4/4: make a commit on `main` - watch the history fork!";
        return "Done!";
    };
    l.isComplete = [](const Repo& repo, const std::string&) {
        return hasOwnCommit(repo, "feature", "main") && hasOwnCommit(repo, "main", "feature");
    };
    return l;
}

// Level 5 helper: is everything on `branch` already part of main?
bool mergedIntoMain(const Repo& repo, const std::string& branch) {
    return isAncestor(repo, repo.branches.at(branch), repo.branches.at("main"));
}

Level levelMerge() {
    Level l;
    l.title = "Merge";
    l.goal = "Merge both `hotfix` and `feature` into `main`.";
    l.hints = {
        "Merging brings another branch's work INTO the branch you're on. Stay on `main`.",
        "Type `git merge hotfix`. main is just behind hotfix, so git can fast-forward.",
        "Then `git merge feature`. Both sides have new commits, so git makes a merge commit.",
        "Look at the picture: the merge commit joins the two rows back together.",
    };
    l.lesson = "Fast-forward: if your branch is just behind, git slides the label forward - no\n"
               "new commit. Otherwise git makes a merge commit with TWO parents, joining the\n"
               "histories. Git combines the files: each branch changed different files here.";
    l.setup = [](Repo& repo) {
        init(repo);
        writeFile(repo, "app.txt", "version 1\n");
        add(repo, "app.txt");
        commit(repo, "Start the app");
        writeFile(repo, "readme.txt", "My project\n");
        add(repo, "readme.txt");
        commit(repo, "Add readme");

        createBranch(repo, "hotfix");
        switchBranch(repo, "hotfix");
        writeFile(repo, "app.txt", "version 1\nfixed a crash\n");
        add(repo, "app.txt");
        commit(repo, "Fix crash");

        switchBranch(repo, "main");
        createBranch(repo, "feature");
        switchBranch(repo, "feature");
        writeFile(repo, "login.txt", "login page\n");
        add(repo, "login.txt");
        commit(repo, "Add login page");
        writeFile(repo, "login.txt", "login page\nwith password box\n");
        add(repo, "login.txt");
        commit(repo, "Add password box");

        switchBranch(repo, "main");
    };
    l.liveGoal = [](const Repo& repo) -> std::string {
        bool hotfix = mergedIntoMain(repo, "hotfix");
        bool feature = mergedIntoMain(repo, "feature");
        if (repo.head != "main") {
            return "Switch back to `main` - you merge INTO the branch you're on.";
        }
        if (!hotfix && !feature) {
            return "Step 1/2: merge `hotfix` into `main`. main is just behind it - "
                   "watch for a fast-forward.";
        }
        if (!feature) {
            return "Step 2/2: merge `feature`. Both branches have new commits now, so git "
                   "makes a merge commit.";
        }
        if (!hotfix) return "Step 2/2: now merge `hotfix` too.";
        return "Done!";
    };
    l.isComplete = [](const Repo& repo, const std::string&) {
        return mergedIntoMain(repo, "hotfix") && mergedIntoMain(repo, "feature");
    };
    return l;
}

// --- Remote levels ------------------------------------------------------

// Plays a teammate: clones the server into their own repo, commits a
// file, and pushes it back. Uses the real commands, like a real person.
void teammateCommits(Server& server, const std::string& file, const std::string& content,
                     const std::string& message) {
    Repo mate;
    mate.server = server;
    if (server.branches.empty()) {
        init(mate);
        remoteAdd(mate, "origin", server.url);
    } else {
        clone(mate, server.url);
    }
    writeFile(mate, file, content);
    add(mate, file);
    commit(mate, message);
    push(mate, "main");
    server = mate.server;
}

bool serverMatchesMain(const Repo& repo) {
    auto onServer = repo.server.branches.find("main");
    auto local = repo.branches.find("main");
    return onServer != repo.server.branches.end() && local != repo.branches.end() &&
           onServer->second == local->second;
}

const char* kYourServer = "https://example.com/you/project.git";
const char* kTeamServer = "https://example.com/team/project.git";

Level levelRemote() {
    Level l;
    l.title = "Remote";
    l.goal = std::string("Connect your repo to the server at ") + kYourServer +
             " and push `main` to it.";
    l.hints = {
        "A remote is a copy of the repo on a server. Its usual nickname is `origin`.",
        std::string("Connect it: `git remote add origin ") + kYourServer + "`",
        "Upload your commits: `git push -u origin main` (later, just `git push`).",
        "Compare the IDs: the server's main and your main should match after pushing.",
    };
    l.lesson = "`git remote add` saves the server's address under a nickname (origin).\n"
               "`git push` uploads your commits and moves the server's branch. The red\n"
               "origin/main label shows where your repo last saw the server's main.";
    l.setup = [](Repo& repo) {
        repo.server.exists = true;
        repo.server.url = kYourServer;
        init(repo);
        writeFile(repo, "app.txt", "version 1\n");
        add(repo, "app.txt");
        commit(repo, "Start the app");
        writeFile(repo, "readme.txt", "My project\n");
        add(repo, "readme.txt");
        commit(repo, "Add readme");
    };
    l.liveGoal = [](const Repo& repo) -> std::string {
        if (repo.originUrl.empty()) {
            return std::string("Step 1/2: connect the server: `git remote add origin ") +
                   kYourServer + "`";
        }
        if (!serverMatchesMain(repo)) {
            return "Step 2/2: push `main` to origin, then compare the IDs.";
        }
        return "Done!";
    };
    l.isComplete = [](const Repo& repo, const std::string&) { return serverMatchesMain(repo); };
    return l;
}

const char* kTeammateMessage = "Add contact page";

bool teammatePushed(const Repo& repo) {
    for (const auto& entry : repo.server.commits) {
        if (entry.second.message == kTeammateMessage) return true;
    }
    return false;
}

// Do you have the teammate's commit in your main?
bool haveTeammateWork(const Repo& repo) {
    auto local = repo.branches.find("main");
    if (local == repo.branches.end()) return false;
    for (const auto& entry : repo.commits) {
        if (entry.second.message == kTeammateMessage) {
            return isAncestor(repo, entry.first, local->second);
        }
    }
    return false;
}

// Have you made a commit the server doesn't have?
bool haveOwnCommit(const Repo& repo) {
    auto local = repo.branches.find("main");
    return local != repo.branches.end() && !repo.server.commits.count(local->second);
}

Level levelPull() {
    Level l;
    l.title = "Pull";
    l.goal = "Clone the team's project, commit your own work, and get it onto the server "
             "alongside your teammate's.";
    l.hints = {
        std::string("Copy the project: `git clone ") + kTeamServer + "`",
        "Make a commit of your own (edit, add, commit).",
        "`git push` gets rejected when someone pushed before you. `git fetch` shows why.",
        "`git pull` = fetch + merge: it brings their commit into your main.",
        "After pulling, `git push` works because you now have everything origin has.",
    };
    l.lesson = "Teammates push to the same server. If they push first, yours is rejected so\n"
               "their work isn't lost. `git fetch` downloads it (moving origin/main), and\n"
               "`git pull` = fetch + merge. Then your push goes through.";
    l.setup = [](Repo& repo) {
        repo.server.exists = true;
        repo.server.url = kTeamServer;
        teammateCommits(repo.server, "index.txt", "Welcome!\n", "Create website");
        teammateCommits(repo.server, "style.txt", "blue theme\n", "Add styles");
    };
    // Once you've committed, the teammate pushes something new.
    l.afterCommand = [](Repo& repo, const std::string&) -> std::string {
        if (!haveOwnCommit(repo) || teammatePushed(repo)) return "";
        std::string oldTip = repo.server.branches.at("main");
        teammateCommits(repo.server, "contact.txt", "email us\n", kTeammateMessage);
        std::string newTip = repo.server.branches.at("main");
        std::string known = repo.remoteBranches.count("main") ? repo.remoteBranches.at("main")
                                                              : oldTip;
        return "*** Meanwhile, your teammate pushed " + newTip + " to the server! ***\n"
               "The server's main moved from " + oldTip + " to " + newTip +
               " (drawn in green: a new fork).\n"
               "Your origin/main still says " + known + " - your repo won't know about " +
               newTip + " until you `git fetch`.";
    };
    l.liveGoal = [](const Repo& repo) -> std::string {
        if (!repo.initialized) {
            return std::string("Step 1/4: clone the project: `git clone ") + kTeamServer + "`";
        }
        if (!teammatePushed(repo)) return "Step 2/4: make a commit of your own.";
        if (!haveTeammateWork(repo)) {
            return "Step 3/4: your teammate pushed too! Try `git push`, then get their work "
                   "with `git pull`.";
        }
        if (!serverMatchesMain(repo)) return "Step 4/4: now `git push` your work.";
        return "Done!";
    };
    l.isComplete = [](const Repo& repo, const std::string&) {
        // The teammate only pushes after you commit, so this also means you committed.
        return haveTeammateWork(repo) && serverMatchesMain(repo);
    };
    return l;
}

// --- Rebase level ---------------------------------------------------------

// Is there a merge commit anywhere in this branch's history?
bool hasMergeCommit(const Repo& repo, const std::string& branch) {
    std::vector<std::string> stack = {repo.branches.at(branch)};
    std::set<std::string> seen;
    while (!stack.empty()) {
        std::string id = stack.back();
        stack.pop_back();
        if (!seen.insert(id).second) continue;
        const Commit& c = repo.commits.at(id);
        if (c.parents.size() > 1) return true;
        for (const std::string& p : c.parents) stack.push_back(p);
    }
    return false;
}

// Is a commit with this message part of the branch's history?
bool branchHas(const Repo& repo, const std::string& branch, const std::string& message) {
    for (const auto& [id, c] : repo.commits) {
        if (c.message == message && isAncestor(repo, id, repo.branches.at(branch))) return true;
    }
    return false;
}

const char* kSearch1 = "Add search box";
const char* kSearch2 = "Style search box";
const char* kMainFix = "Update footer";

Level levelRebase() {
    Level l;
    l.title = "Rebase";
    l.goal = "Move `feature` on top of `main` with a rebase, then bring it into `main` "
             "without a merge commit.";
    l.hints = {
        "Rebase replays your branch's commits on top of another branch.",
        "You're on `feature`. Type `git rebase main` and compare the IDs before and after.",
        "Now `git switch main` and `git merge feature` - it will be a fast-forward.",
        "Made a merge commit by mistake? Type `reset` and rebase first.",
    };
    l.lesson = "Rebase copies your commits onto a new base: same changes, NEW IDs, and a\n"
               "straight-line history. Golden rule: only rebase commits you haven't pushed -\n"
               "teammates may already have the old IDs.";
    l.setup = [](Repo& repo) {
        init(repo);
        writeFile(repo, "index.txt", "Home page\n");
        add(repo, "index.txt");
        commit(repo, "Create website");
        writeFile(repo, "footer.txt", "(c) 2025\n");
        add(repo, "footer.txt");
        commit(repo, "Add footer");

        createBranch(repo, "feature");
        switchBranch(repo, "feature");
        writeFile(repo, "search.txt", "search box\n");
        add(repo, "search.txt");
        commit(repo, kSearch1);
        writeFile(repo, "search.txt", "search box\nblue border\n");
        add(repo, "search.txt");
        commit(repo, kSearch2);

        switchBranch(repo, "main");
        writeFile(repo, "footer.txt", "(c) 2026\n");
        add(repo, "footer.txt");
        commit(repo, kMainFix);

        switchBranch(repo, "feature");  // the player starts on feature
    };
    l.liveGoal = [](const Repo& repo) -> std::string {
        if (hasMergeCommit(repo, "main") || hasMergeCommit(repo, "feature")) {
            return "That made a merge commit, but this level wants a straight line. "
                   "Type `reset` and rebase first.";
        }
        bool rebased = isAncestor(repo, repo.branches.at("main"), repo.branches.at("feature"));
        if (!rebased) {
            if (repo.head != "feature") return "Step 1/2: switch to `feature` (the branch to move).";
            return "Step 1/2: on `feature`, run `git rebase main`. Watch the IDs change!";
        }
        if (repo.branches.at("main") != repo.branches.at("feature")) {
            return "Step 2/2: switch to `main` and `git merge feature` - no merge commit needed.";
        }
        return "Done!";
    };
    l.isComplete = [](const Repo& repo, const std::string&) {
        return repo.branches.at("main") == repo.branches.at("feature") &&
               !hasMergeCommit(repo, "main") && branchHas(repo, "main", kSearch1) &&
               branchHas(repo, "main", kSearch2) && branchHas(repo, "main", kMainFix);
    };
    return l;
}

}  // namespace

std::string currentGoal(const Level& level, const Repo& repo) {
    return level.liveGoal ? level.liveGoal(repo) : level.goal;
}

std::vector<Level> allLevels() {
    return {levelInit(), levelFirstCommit(), levelHistory(), levelBranches(),
            levelMerge(), levelRemote(), levelPull(), levelRebase()};
}
