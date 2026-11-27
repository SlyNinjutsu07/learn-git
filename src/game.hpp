// Git Quest - the game: levels, game commands and the main loop.
// The Game struct and handleInput hold all the rules and don't touch the
// screen, so tests can play through levels. runGame does the I/O.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "levels.hpp"
#include "repo.hpp"

enum class Tone { Normal, Error, Success };

struct Game {
    std::vector<Level> levels;
    size_t current = 0;           // index into levels
    Repo repo;
    size_t hintsShown = 0;        // how many hints of this level were shown
    bool waitingForNext = false;  // level beaten, waiting for Enter
    bool finished = false;        // every level beaten
    bool quit = false;
    std::string message;          // shown under the screen
    Tone tone = Tone::Normal;

    // Right after a rebase: the repo as it was, so the screen can show
    // "Before:" and "After:" pictures. Cleared by the next input.
    bool showBefore = false;
    Repo before;

    // Commits that just arrived from the server (fetch/pull), drawn in
    // green for one screen. Cleared by the next input.
    std::set<std::string> justFetched;
};

Game newGame();
void startLevel(Game& game, size_t index);

// Runs one line the player typed: a game command (help, hint, ...) or a
// git/edit command. Updates game.message and moves between levels.
void handleInput(Game& game, const std::string& line);

// The header line, e.g. "Level 2/3: First commit".
std::string levelTitle(const Game& game);

// The interactive loop. Returns the program's exit code.
int runGame();
