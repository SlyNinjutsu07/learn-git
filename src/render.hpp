// Git Quest - screen drawing.
// Builds the picture of the repo as a string. Never changes the repo
// and never prints: the game loop prints what this returns.

#pragma once

#include <set>
#include <string>

#include "repo.hpp"

// Turns colors on or off (off for tests or plain terminals).
struct RenderOptions {
    bool color = true;
    std::set<std::string> highlight;  // commit IDs to draw in green (e.g. just fetched)
};

// The whole screen: header, goal, files, and commit history.
// An empty goal leaves the goal line out.
// If `before` is given (e.g. right after a rebase), the history shows the
// old picture labelled "Before:" with the current one under it as "After:".
std::string renderScreen(const Repo& repo, const std::string& title, const std::string& goal,
                         const RenderOptions& opts, const Repo* before = nullptr);

// The commit history picture (see graph.hpp) plus a line saying where HEAD is.
std::string renderHistory(const Repo& repo, const RenderOptions& opts);
