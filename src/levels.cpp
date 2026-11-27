// Git Quest - level definitions. See levels.hpp for the overview.

#include "levels.hpp"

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

}  // namespace

std::string currentGoal(const Level& level, const Repo& repo) {
    return level.liveGoal ? level.liveGoal(repo) : level.goal;
}

std::vector<Level> allLevels() {
    return {levelInit(), levelFirstCommit(), levelHistory(), levelBranches(),
            levelMerge()};
}
