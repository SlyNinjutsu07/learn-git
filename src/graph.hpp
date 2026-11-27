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

#include <set>
#include <string>
#include <utility>
#include <vector>

#include "repo.hpp"

// Optional extras for the picture.
struct GraphExtras {
    std::set<std::string> highlight;  // commit IDs drawn in green ("new!")
    // Extra green labels as (commit id, text). Each also gets a row, like a
    // branch does. Used for server commits you haven't fetched yet.
    std::vector<std::pair<std::string, std::string>> labels;
};

// One string per screen line. `color` turns ANSI colors on.
std::vector<std::string> drawGraph(const Repo& repo, bool color,
                                   const GraphExtras& extras = GraphExtras{});
