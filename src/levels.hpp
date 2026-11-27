// Git Quest - level definitions.
// Each level sets up a repo, tells the player a goal, and checks after
// every command whether the goal has been reached.

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "repo.hpp"

struct Level {
    std::string title;               // e.g. "First commit"
    std::string goal;                // what the player must do

    // Optional: a goal that changes as the player makes progress, e.g.
    // "Make 1 more commit". When empty, `goal` is used as-is.
    std::function<std::string(const Repo&)> liveGoal;
    std::vector<std::string> hints;  // shown one at a time by `hint`
    std::string lesson;              // shown when the level is beaten

    // Puts the repo in the level's starting state.
    std::function<void(Repo&)> setup;

    // Optional: runs after each successful command and may change the
    // world (e.g. a teammate pushes). Returns extra text to show, or "".
    std::function<std::string(Repo&, const std::string& lastCommand)> afterCommand;

    // Checked after each successful command. `lastCommand` is the first
    // two words of what was just run, e.g. "git log" or "edit hello.txt".
    std::function<bool(const Repo&, const std::string& lastCommand)> isComplete;
};

// The goal to show right now (liveGoal if the level has one).
std::string currentGoal(const Level& level, const Repo& repo);

// Every level in play order.
std::vector<Level> allLevels();
