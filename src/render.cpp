// Git Quest - screen drawing. See render.hpp for the overview.

#include "render.hpp"

#include "colors.hpp"
#include "graph.hpp"

namespace {

using color::kCyan;
using color::kDim;
using color::kGreen;
using color::kRed;
using color::kReset;
using color::kYellow;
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
    std::string headId = headCommitId(repo);
    if (headId.empty()) {
        return paint("(no commits yet)", kDim, opts) + "   (" +
               paint("HEAD -> ", kCyan, opts) + paint(repo.head, kYellow, opts) + ")";
    }
    // Every line after the first needs the same indent renderScreen gives it.
    std::string out;
    for (const std::string& line : drawGraph(repo, opts.color)) {
        out += (out.empty() ? "" : "\n  ") + line;
    }
    out += "\n  HEAD: " + paint(repo.head, kYellow, opts) + " at " + headId +
           "  \"" + repo.commits.at(headId).message + "\"";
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
