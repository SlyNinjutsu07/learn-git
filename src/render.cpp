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

// The server, and what's on it right now. Compare its IDs with the
// origin/... labels: those show where your repo last SAW the server.
std::string renderServer(const Repo& repo, const RenderOptions& opts) {
    std::string out = "  Server:      " + repo.server.url;
    out += repo.originUrl.empty() ? paint("  (not connected yet)", kDim, opts)
                                  : "  (your " + paint("origin", kRed, opts) + ")";
    out += "\n  On server:   ";
    if (repo.server.branches.empty()) {
        return out + paint("(empty)", kDim, opts) + "\n";
    }
    bool first = true;
    for (const auto& [name, tip] : repo.server.branches) {
        out += (first ? "" : ", ") + paint(name, kYellow, opts) + " at " + tip;
        first = false;
    }
    return out + "  (" + std::to_string(repo.server.commits.size()) + " commits)\n";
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
    // Commits on the server that you haven't fetched yet are drawn too, in
    // green, so you can SEE a teammate's push. They're not in your repo
    // yet, so we draw from a copy with them added. Your origin/main label
    // stays put until you fetch - that's how real git works.
    Repo view = repo;
    GraphExtras extras;
    extras.highlight = opts.highlight;
    if (!repo.originUrl.empty()) {
        for (const auto& [id, commit] : repo.server.commits) {
            if (!view.commits.count(id)) {
                view.commits[id] = commit;
                extras.highlight.insert(id);
            }
        }
        for (const auto& [name, tip] : repo.server.branches) {
            if (!repo.commits.count(tip)) {
                extras.labels.push_back({tip, "server's " + name + ", not fetched yet"});
            }
        }
    }

    // Every line after the first needs the same indent renderScreen gives it.
    std::string out;
    for (const std::string& line : drawGraph(view, opts.color, extras)) {
        out += (out.empty() ? "" : "\n  ") + line;
    }
    out += "\n  HEAD: " + paint(repo.head, kYellow, opts) + " at " + headId +
           "  \"" + repo.commits.at(headId).message + "\"";
    return out;
}

std::string renderScreen(const Repo& repo, const std::string& title, const std::string& goal,
                         const RenderOptions& opts, const Repo* before) {
    std::string out;
    out += " " + paint(title, kCyan, opts) + "\n";
    if (!goal.empty()) {
        out += " Goal: " + goal + "\n";
    }
    out += kDivider;
    out += "  Working dir: " + renderWorkdir(repo, opts) + "\n";
    out += "  Staged:      " + renderStaged(repo, opts) + "\n";
    if (repo.server.exists) {
        out += renderServer(repo, opts);
    }
    out += "\n";
    if (before) {
        // Both pictures put commits in the same columns, so the commits they
        // share line up and the moved ones stand out.
        out += "  " + paint("Before:", kDim, opts) + "\n";
        for (const std::string& line : drawGraph(*before, opts.color)) {
            out += "  " + line + "\n";
        }
        out += "  " + paint("After:", kDim, opts) + "\n";
    }
    out += "  " + renderHistory(repo, opts) + "\n";
    out += kDivider;
    return out;
}
