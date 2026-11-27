// Git Quest - draws the commit history as a picture.
//
// Each branch gets its own row; a branch that splits off is drawn below
// the commit it started from. Commits line up in columns by "depth"
// (how many commits from the first one), so you can compare rows:
//
//   a1f3 ── b72c ── e9d0   (HEAD -> main)
//            │
//            └───── c4e1 ── f02a   (feature)

#pragma once

#include <string>
#include <vector>

#include "repo.hpp"

// One string per screen line. `color` turns ANSI colors on.
std::vector<std::string> drawGraph(const Repo& repo, bool color);
