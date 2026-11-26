// Git Quest - command parser.
// Turns one line the player typed into calls on the repo model.

#pragma once

#include <string>
#include <vector>

#include "repo.hpp"

// Splits a line into words. Text in "double" or 'single' quotes stays
// together as one word, so `git commit -m "my first commit"` works.
std::vector<std::string> tokenize(const std::string& line);

// Runs one command, e.g. "git add hello.txt" or "edit notes.txt".
Result runCommand(Repo& repo, const std::string& line);
