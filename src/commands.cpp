// Git Quest - command parser. See commands.hpp for the overview.

#include "commands.hpp"

#include <cctype>

namespace {

// Joins words back together with spaces, starting at index `from`.
std::string joinFrom(const std::vector<std::string>& words, size_t from) {
    std::string out;
    for (size_t i = from; i < words.size(); i++) {
        if (!out.empty()) {
            out += " ";
        }
        out += words[i];
    }
    return out;
}

// `edit <file> [text...]`. With no text, adds a numbered line so every
// edit is a real change the player can stage and commit.
Result runEdit(Repo& repo, const std::vector<std::string>& words) {
    if (words.size() < 2) {
        return {false, "Usage: edit <file> [text]   e.g. `edit hello.txt`"};
    }
    const std::string& name = words[1];
    std::string text = joinFrom(words, 2);
    if (text.empty()) {
        std::string old = repo.workdir.count(name) ? repo.workdir[name] : "";
        int lines = 0;
        for (char ch : old) {
            lines += (ch == '\n');
        }
        text = old + "line " + std::to_string(lines + 1) + "\n";
    } else {
        text += "\n";
    }
    return writeFile(repo, name, text);
}

// `git commit -m "message"`. Unquoted words after -m are joined too.
Result runCommit(Repo& repo, const std::vector<std::string>& words) {
    if (words.size() < 3 || words[2] != "-m") {
        return {false, "Use: git commit -m \"describe your change\""};
    }
    return commit(repo, joinFrom(words, 3));
}

// `git branch` lists, `git branch <name>` creates.
Result runBranch(Repo& repo, const std::vector<std::string>& words) {
    if (words.size() == 2) return listBranches(repo);
    if (words.size() == 3) return createBranch(repo, words[2]);
    return {false, "Use `git branch` to list branches or `git branch <name>` to make one."};
}

// `git switch <name>` / `git checkout <name>`, plus `switch -c` and
// `checkout -b`, which create the branch and switch in one go.
Result runSwitch(Repo& repo, const std::vector<std::string>& words) {
    const std::string& sub = words[1];
    const std::string createFlag = (sub == "switch") ? "-c" : "-b";
    if (words.size() == 3 && words[2] != createFlag) {
        return switchBranch(repo, words[2]);
    }
    if (words.size() == 4 && words[2] == createFlag) {
        Result made = createBranch(repo, words[3]);
        if (!made.ok) return made;
        Result moved = switchBranch(repo, words[3]);
        if (!moved.ok) return moved;
        return {true, "Created branch '" + words[3] + "' and switched to it."};
    }
    return {false, "Use `git " + sub + " <branch>` or `git " + sub + " " + createFlag +
                   " <new-branch>`."};
}

// `git merge <branch>` or `git merge <branch> -m "message"`.
Result runMerge(Repo& repo, const std::vector<std::string>& words) {
    if (words.size() == 3 && words[2] != "-m") {
        return merge(repo, words[2]);
    }
    if (words.size() >= 5 && words[3] == "-m") {
        return merge(repo, words[2], joinFrom(words, 4));
    }
    return {false, "Use `git merge <branch>` to bring that branch into the one you're on."};
}

Result runGit(Repo& repo, const std::vector<std::string>& words) {
    if (words.size() < 2) {
        return {false, "git what? Try `git init`, `git status`, `git add`, `git commit` or `git log`."};
    }
    const std::string& sub = words[1];
    if (sub == "init")   return init(repo);
    if (sub == "status") return status(repo);
    if (sub == "log")    return log(repo);
    if (sub == "commit") return runCommit(repo, words);
    if (sub == "branch") return runBranch(repo, words);
    if (sub == "merge")  return runMerge(repo, words);
    if (sub == "switch" || sub == "checkout") return runSwitch(repo, words);
    if (sub == "add") {
        if (words.size() < 3) {
            return {false, "Add what? e.g. `git add hello.txt` or `git add .`"};
        }
        // `git add a.txt b.txt` stages each file; stop at the first error.
        std::string out;
        for (size_t i = 2; i < words.size(); i++) {
            Result r = add(repo, words[i]);
            if (!r.ok) {
                return {false, out + r.message};
            }
            out += r.message + (i + 1 < words.size() ? "\n" : "");
        }
        return {true, out};
    }
    return {false, "'git " + sub + "' isn't in the game yet."};
}

}  // namespace

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> words;
    std::string current;
    bool inWord = false;
    char quote = 0;  // the quote char we're inside, or 0

    for (char ch : line) {
        if (quote) {
            if (ch == quote) {
                quote = 0;
            } else {
                current += ch;
            }
        } else if (ch == '"' || ch == '\'') {
            quote = ch;
            inWord = true;  // "" still counts as a (empty) word
        } else if (std::isspace(static_cast<unsigned char>(ch))) {
            if (inWord) {
                words.push_back(current);
                current.clear();
                inWord = false;
            }
        } else {
            current += ch;
            inWord = true;
        }
    }
    if (inWord) {
        words.push_back(current);
    }
    return words;
}

Result runCommand(Repo& repo, const std::string& line) {
    std::vector<std::string> words = tokenize(line);
    if (words.empty()) {
        return {true, ""};
    }
    if (words[0] == "git")  return runGit(repo, words);
    if (words[0] == "edit") return runEdit(repo, words);
    return {false, "Unknown command '" + words[0] + "'. Type `help` to see what you can do."};
}
