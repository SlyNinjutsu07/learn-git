// Git Quest - the game. See game.hpp for the overview.

#include "game.hpp"

#include <cstdlib>
#include <iostream>

#include <unistd.h>  // isatty

#include "commands.hpp"
#include "input.hpp"
#include "render.hpp"

namespace {

const char* kHelp =
    "Game commands:\n"
    "  goal    show what to do in this level\n"
    "  hint    get a hint (type it again for more)\n"
    "  reset   restart this level\n"
    "  levels  list every level\n"
    "  level N jump to level N (e.g. `level 5`)\n"
    "  help    show this list\n"
    "  quit    leave the game\n"
    "Git commands:\n"
    "  git init                  create a repository\n"
    "  git status                see what's changed\n"
    "  git add <file> | .        stage a file (or every change)\n"
    "  git commit -m \"message\"   save staged files as a commit\n"
    "  git log                   list commits, newest first\n"
    "  git branch [name]         list branches, or make a new one\n"
    "  git switch <branch>       move to a branch (-c to create it too)\n"
    "  git checkout <branch>     older way to switch (-b to create)\n"
    "  git merge <branch>        bring a branch into the one you're on\n"
    "  git rebase <branch>       replay your commits on top of a branch\n"
    "  git remote add origin <url>   connect to a server\n"
    "  git clone <url>           copy a repo from a server\n"
    "  git push                  upload your branch to origin\n"
    "  git fetch                 download new commits (moves origin/...)\n"
    "  git pull                  fetch + merge into your branch\n"
    "Files:\n"
    "  edit <file> [text]        create or change a file\n"
    "Tip: Up/Down arrows bring back earlier commands.";

const char* kEnding =
    "==============================================\n"
    "        *** YOU BEAT GIT QUEST! ***\n"
    "==============================================\n"
    "You can now: init, add, commit, log, branch, switch, merge,\n"
    "remote, push, fetch, pull, clone and rebase.\n"
    "Try them for real on your next project - you're ready.\n"
    "Keep experimenting here, replay with `level N`, or type `quit`.";

void say(Game& game, const std::string& text, Tone tone) {
    game.message = text;
    game.tone = tone;
}

// "git commit -m hi" -> "git commit". Levels check this.
std::string commandName(const std::string& line) {
    std::vector<std::string> words = tokenize(line);
    if (words.empty()) return "";
    return words.size() == 1 ? words[0] : words[0] + " " + words[1];
}

void showHint(Game& game) {
    const Level& level = game.levels[game.current];
    if (game.hintsShown < level.hints.size()) {
        game.hintsShown++;
    }
    std::string text = "Hint " + std::to_string(game.hintsShown) + "/" +
                       std::to_string(level.hints.size()) + ": " +
                       level.hints[game.hintsShown - 1];
    say(game, text, Tone::Normal);
}

void winLevel(Game& game, const std::string& commandOutput) {
    const Level& level = game.levels[game.current];
    std::string text = commandOutput;
    while (!text.empty() && text.back() == '\n') {
        text.pop_back();  // e.g. git log ends with a newline
    }
    if (!text.empty()) {
        text += "\n\n";
    }
    text += "*** Level complete! ***\n" + level.lesson + "\n\n";
    if (game.current + 1 < game.levels.size()) {
        game.waitingForNext = true;
        text += "Press Enter to start level " + std::to_string(game.current + 2) + ".";
    } else {
        game.finished = true;
        text += kEnding;
    }
    say(game, text, Tone::Success);
}

std::string levelList(const Game& game) {
    std::string out = "Levels:\n";
    for (size_t i = 0; i < game.levels.size(); i++) {
        out += (i == game.current ? "  > " : "    ") + std::to_string(i + 1) + ". " +
               game.levels[i].title + "\n";
    }
    return out + "Type `level N` to jump to one.";
}

// `level N`: jump straight to a level (1-based).
void jumpToLevel(Game& game, const std::string& arg) {
    size_t n = 0;
    for (char ch : arg) {
        if (ch < '0' || ch > '9' || n > game.levels.size()) {
            n = 0;
            break;
        }
        n = n * 10 + (ch - '0');
    }
    if (n < 1 || n > game.levels.size()) {
        say(game, "There's no level '" + arg + "'. Pick 1 to " +
                  std::to_string(game.levels.size()) + " (see `levels`).", Tone::Error);
        return;
    }
    startLevel(game, n - 1);
    say(game, "Level " + std::to_string(n) + ": " +
              currentGoal(game.levels[game.current], game.repo), Tone::Normal);
}

// Game commands. Returns false if the line isn't one of them.
bool handleGameCommand(Game& game, const std::string& word) {
    if (word == "quit" || word == "exit") {
        game.quit = true;
    } else if (word == "help") {
        say(game, kHelp, Tone::Normal);
    } else if (word == "goal") {
        say(game, "Goal: " + currentGoal(game.levels[game.current], game.repo), Tone::Normal);
    } else if (word == "hint") {
        showHint(game);
    } else if (word == "levels") {
        say(game, levelList(game), Tone::Normal);
    } else if (word == "reset") {
        startLevel(game, game.current);
        say(game, "Level restarted.", Tone::Normal);
    } else {
        return false;
    }
    return true;
}

}  // namespace

Game newGame() {
    Game game;
    game.levels = allLevels();
    startLevel(game, 0);
    say(game, "Welcome to Git Quest! Read the goal above. Stuck? Type `hint` or `help`.",
        Tone::Normal);
    return game;
}

void startLevel(Game& game, size_t index) {
    game.current = index;
    game.repo = Repo{};
    game.levels[index].setup(game.repo);
    game.hintsShown = 0;
    game.waitingForNext = false;
    game.finished = false;
    say(game, "", Tone::Normal);
}

std::string levelTitle(const Game& game) {
    std::string title = "Level " + std::to_string(game.current + 1) + "/" +
                        std::to_string(game.levels.size()) + ": " +
                        game.levels[game.current].title;
    return game.finished ? title + "  (complete - free play)" : title;
}

void handleInput(Game& game, const std::string& line) {
    std::vector<std::string> words = tokenize(line);
    game.showBefore = false;  // the before/after view lasts one screen
    game.justFetched.clear();  // so does the "just fetched" highlight

    // `level N` works anywhere, even on the "press Enter" screen.
    if (!words.empty() && words[0] == "level") {
        if (words.size() != 2) {
            say(game, "Use `level N`, e.g. `level 5`. Type `levels` to see them all.", Tone::Error);
        } else {
            jumpToLevel(game, words[1]);
        }
        return;
    }
    if (game.waitingForNext) {
        if (!words.empty() && (words[0] == "quit" || words[0] == "exit")) {
            game.quit = true;
            return;
        }
        startLevel(game, game.current + 1);
        say(game, "Level " + std::to_string(game.current + 1) + ": " +
                  currentGoal(game.levels[game.current], game.repo), Tone::Normal);
        return;
    }
    if (words.empty()) {
        say(game, "", Tone::Normal);
        return;
    }
    if (words.size() == 1 && handleGameCommand(game, words[0])) {
        return;
    }

    std::string name = commandName(line);
    bool isRebase = name == "git rebase";
    if (isRebase) game.before = game.repo;  // snapshot for the before/after view
    bool downloads = name == "git fetch" || name == "git pull";
    std::set<std::string> hadBefore;
    if (downloads) {
        for (const auto& entry : game.repo.commits) hadBefore.insert(entry.first);
    }
    Result r = runCommand(game.repo, line);
    if (downloads) {  // a pull can fail at the merge step after fetching
        for (const auto& entry : game.repo.commits) {
            if (!hadBefore.count(entry.first)) game.justFetched.insert(entry.first);
        }
    }
    if (!r.ok) {
        say(game, r.message, Tone::Error);
        return;
    }
    // A rebase that only slid forward has nothing interesting to compare.
    game.showBefore = isRebase && r.message.find("NEW ID") != std::string::npos;
    const Level& level = game.levels[game.current];
    if (!game.finished && level.afterCommand) {
        std::string event = level.afterCommand(game.repo, commandName(line));
        if (!event.empty()) r.message += "\n\n" + event;
    }
    if (!game.finished && level.isComplete(game.repo, commandName(line))) {
        winLevel(game, r.message);
        return;
    }
    say(game, r.message, Tone::Normal);
}

int runGame() {
    // Colors and screen clearing only make sense in a real terminal.
    // Setting NO_COLOR=1 turns them off too.
    bool interactive = isatty(STDOUT_FILENO) && std::getenv("NO_COLOR") == nullptr;
    RenderOptions baseOpts;
    baseOpts.color = interactive;

    Game game = newGame();
    LineEditor editor;  // keeps command history between lines
    std::string line;

    while (!game.quit) {
        if (interactive) {
            std::cout << "\033[2J\033[H";  // clear screen, cursor to top
        }
        RenderOptions opts = baseOpts;
        opts.highlight = game.justFetched;
        std::cout << renderScreen(game.repo, levelTitle(game),
                                  currentGoal(game.levels[game.current], game.repo), opts,
                                  game.showBefore ? &game.before : nullptr);
        if (!game.message.empty()) {
            const char* color = game.tone == Tone::Error     ? "\033[31m"
                                : game.tone == Tone::Success ? "\033[32m"
                                                             : "";
            bool painted = opts.color && *color;
            std::cout << (painted ? color : "") << game.message
                      << (painted ? "\033[0m" : "") << "\n";
        }
        if (!readLine("> ", editor, line)) {  // Ctrl-D, Ctrl-C or end of input
            break;
        }
        handleInput(game, line);
    }

    std::cout << "Bye!\n";
    return 0;
}
