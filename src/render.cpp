// Git Quest - screen drawing. See render.hpp for the overview.

#include "render.hpp"

#include <algorithm>
#include <vector>

namespace {

// ANSI color codes. Each one changes the text color until kReset.
const char* kReset  = "\033[0m";
const char* kRed    = "\033[31m";
const char* kGreen  = "\033[32m";
const char* kYellow = "\033[33m";
const char* kCyan   = "\033[36m";
const char* kDim    = "\033[2m";

const size_t kMaxShownCommits = 6;  // keeps long histories on one line
const std::string kDivider =
    " ────────────────────────────────────────────\n";

std::string paint(const std::string& text, const char* color, const RenderOptions& opts) {
    return opts.color ? color + text + kReset : text;
}

// Working dir: red = has changes `git add` would pick up, plain = saved.
std::string renderWorkdir(const Repo& repo, const RenderOptions& opts) {
    if (repo.workdir.empty()) {
        return paint("(empty - create a file with `edit <name>`)", kDim, opts);
    }
    std::string out;
    for (const auto& entry : repo.workdir) {
        const std::string& name = entry.first;
        bool changed = !repo.initialized || hasUnstagedChange(repo, name);
        out += (changed ? paint(name, kRed, opts) : name) + "  ";
    }
    return out;
}

std::string renderStaged(const Repo& repo, const RenderOptions& opts) {
    if (repo.staged.empty()) {
        return paint("(nothing)", kDim, opts);
    }
    std::string out;
    for (const auto& entry : repo.staged) {
        out += paint(entry.first, kGreen, opts) + "  ";
    }
    return out;
}

}  // namespace

std::string renderHistory(const Repo& repo, const RenderOptions& opts) {
    if (!repo.initialized) {
        return paint("(not a git repository yet - type `git init`)", kDim, opts);
    }
    // Walk back from HEAD, then flip so the oldest commit is on the left.
    std::vector<std::string> ids;
    for (std::string id = headCommitId(repo); !id.empty();) {
        ids.push_back(id);
        const Commit& c = repo.commits.at(id);
        id = c.parents.empty() ? "" : c.parents[0];
    }
    std::reverse(ids.begin(), ids.end());

    std::string label = paint("(" + repo.head + ")", kYellow, opts) +
                        paint(" <- HEAD", kCyan, opts);
    if (ids.empty()) {
        return paint("(no commits yet)", kDim, opts) + "   " + label;
    }

    std::string out;
    size_t start = 0;
    if (ids.size() > kMaxShownCommits) {
        start = ids.size() - kMaxShownCommits;
        out += paint("...", kDim, opts) + " ── ";
    }
    for (size_t i = start; i < ids.size(); i++) {
        out += ids[i];
        if (i + 1 < ids.size()) {
            out += " ── ";
        }
    }
    out += "   " + label;
    out += "\n  latest: \"" + repo.commits.at(ids.back()).message + "\"";
    return out;
}

std::string renderScreen(const Repo& repo, const std::string& title, const std::string& goal,
                         const RenderOptions& opts) {
    std::string out;
    out += " " + paint(title, kCyan, opts) + "\n";
    if (!goal.empty()) {
        out += " Goal: " + goal + "\n";
    }
    out += kDivider;
    out += "  Working dir: " + renderWorkdir(repo, opts) + "\n";
    out += "  Staged:      " + renderStaged(repo, opts) + "\n";
    out += "\n";
    out += "  " + renderHistory(repo, opts) + "\n";
    out += kDivider;
    return out;
}
