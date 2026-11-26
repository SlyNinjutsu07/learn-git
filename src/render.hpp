// Git Quest - screen drawing.
// Builds the picture of the repo as a string. Never changes the repo
// and never prints: the game loop prints what this returns.

#pragma once

#include <string>

#include "repo.hpp"

// Turns colors on or off (off for tests or plain terminals).
struct RenderOptions {
    bool color = true;
};

// The whole screen: header, goal, files, and commit history.
// An empty goal leaves the goal line out.
std::string renderScreen(const Repo& repo, const std::string& title, const std::string& goal,
                         const RenderOptions& opts);

// The straight-line history, e.g. "a1f3 ── b72c   (main) <- HEAD".
std::string renderHistory(const Repo& repo, const RenderOptions& opts);
