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

}  // namespace

std::string currentGoal(const Level& level, const Repo& repo) {
    return level.liveGoal ? level.liveGoal(repo) : level.goal;
}

std::vector<Level> allLevels() {
    return {levelInit(), levelFirstCommit(), levelHistory()};
}
