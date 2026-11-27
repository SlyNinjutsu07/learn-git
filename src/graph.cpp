// Git Quest - commit graph drawing. See graph.hpp for the overview.
//
// How it works:
//  1. Give every commit a depth (0 for the first commit, parent + 1).
//  2. Split commits into rows: walk each branch back from its tip until
//     reaching a commit that already has a row. Those commits get a new
//     row that "forks" from the commit where the walk stopped.
//  3. Order rows so each row comes right under the row it forked from.
//  4. Paint everything onto a grid of character cells, then turn the
//     grid into strings.

#include "graph.hpp"

#include <algorithm>
#include <map>

#include "colors.hpp"

namespace {

const int kStep = 8;            // width of "a1f3 ── "
const int kMaxShownDepths = 6;  // older commits are shown as "..."

struct Row {
    std::vector<std::string> commits;  // oldest first
    std::string forkFrom;              // commit this row splits off from ("" = none)
    int parent = -1;                   // index of the row it splits off from
    std::vector<int> children;
};

// --- The grid ---------------------------------------------------------
struct Cell {
    std::string glyph = " ";  // one character (may be several UTF-8 bytes)
    const char* color = nullptr;
};
using Line = std::vector<Cell>;

void put(Line& line, int col, const std::string& glyph, const char* color = nullptr) {
    if (static_cast<int>(line.size()) <= col) line.resize(col + 1);
    line[col] = {glyph, color};
}

// Writes plain ASCII text one character per cell.
void putText(Line& line, int col, const std::string& text, const char* color = nullptr) {
    for (size_t i = 0; i < text.size(); i++) {
        put(line, col + static_cast<int>(i), std::string(1, text[i]), color);
    }
}

bool isBlank(const Line& line, int from, int to) {
    for (int c = from; c < to && c < static_cast<int>(line.size()); c++) {
        if (line[c].glyph != " ") return false;
    }
    return true;
}

// " ──── " between two things: a space, dashes, a space. With
// `joined`, the dashes start right away so they connect to a "└".
void putDashes(Line& line, int from, int to, bool joined = false) {
    put(line, from, joined ? "─" : " ");
    for (int c = from + 1; c < to - 1; c++) put(line, c, "─");
    put(line, to - 1, " ");
}

// --- Labels like "(HEAD -> main, feature)" ------------------------------
struct Piece {
    std::string text;
    const char* color;
};

// Local branches in yellow, remote-tracking ones (origin/...) in red.
std::vector<Piece> labelPieces(const Repo& repo, const std::string& id,
                               const GraphExtras& extras) {
    std::vector<std::string> names = branchesAt(repo, id);
    size_t localCount = names.size();
    for (const auto& [name, tip] : repo.remoteBranches) {
        if (tip == id) names.push_back("origin/" + name);
    }
    size_t remoteEnd = names.size();
    for (const auto& [tip, text] : extras.labels) {
        if (tip == id) names.push_back(text);
    }
    std::vector<Piece> pieces;
    if (names.empty()) return pieces;
    pieces.push_back({"(", nullptr});
    for (size_t i = 0; i < names.size(); i++) {
        if (i > 0) pieces.push_back({", ", nullptr});
        if (i < localCount && names[i] == repo.head) pieces.push_back({"HEAD -> ", color::kCyan});
        const char* c = i < localCount ? color::kYellow : i < remoteEnd ? color::kRed : color::kGreen;
        pieces.push_back({names[i], c});
    }
    pieces.push_back({")", nullptr});
    return pieces;
}

int piecesWidth(const std::vector<Piece>& pieces) {
    int w = 0;
    for (const Piece& p : pieces) w += static_cast<int>(p.text.size());
    return w;
}

void putPieces(Line& line, int col, const std::vector<Piece>& pieces) {
    for (const Piece& p : pieces) {
        putText(line, col, p.text, p.color);
        col += static_cast<int>(p.text.size());
    }
}

// --- Steps 1-3: depths and rows ----------------------------------------
int depthOf(const Repo& repo, const std::string& id, std::map<std::string, int>& memo) {
    auto it = memo.find(id);
    if (it != memo.end()) return it->second;
    int d = 0;
    for (const std::string& p : repo.commits.at(id).parents) {
        d = std::max(d, depthOf(repo, p, memo) + 1);
    }
    return memo[id] = d;
}

// The tips to draw rows for, in priority order. The first one becomes the
// top line ("the trunk") and the rest branch off it. The server's side
// goes first - commits not fetched yet, then origin/main - so when the
// shared history moves ahead, YOUR main is the one drawn branching off.
// Then local main, the other local branches, and other origin/... ones.
std::vector<std::string> rowTips(const Repo& repo, const GraphExtras& extras) {
    std::vector<std::string> tips;
    for (const auto& entry : extras.labels) tips.push_back(entry.first);
    if (repo.remoteBranches.count("main")) tips.push_back(repo.remoteBranches.at("main"));
    if (repo.branches.count("main")) tips.push_back(repo.branches.at("main"));
    for (const auto& [name, tip] : repo.branches) {
        if (name != "main") tips.push_back(tip);
    }
    for (const auto& [name, tip] : repo.remoteBranches) {
        if (name != "main") tips.push_back(tip);
    }
    return tips;
}

// Adds a row for `tip` and the first-parent chain behind it, stopping at
// a commit that already has a row. Does nothing if `tip` is drawn already.
void addRow(const Repo& repo, const std::string& tip, std::vector<Row>& rows,
            std::map<std::string, int>& rowOf) {
    Row row;
    std::string id = tip;
    while (!id.empty() && !rowOf.count(id)) {
        row.commits.push_back(id);
        const Commit& c = repo.commits.at(id);
        id = c.parents.empty() ? "" : c.parents[0];
    }
    if (row.commits.empty()) return;  // tip already drawn: label only
    std::reverse(row.commits.begin(), row.commits.end());
    row.forkFrom = id;
    int index = static_cast<int>(rows.size());
    if (!id.empty()) {
        row.parent = rowOf[id];
        rows[row.parent].children.push_back(index);
    }
    for (const std::string& c : row.commits) rowOf[c] = index;
    rows.push_back(row);
}

// If a row splits off the very LAST commit of its parent row, and it's
// the only one splitting off there, it isn't really a fork - it just
// continues the line. Join such rows onto their parent, e.g. after a
// rebase, or when main hasn't moved since you branched.
void joinStraightRows(std::vector<Row>& rows, std::map<std::string, int>& rowOf) {
    // Parents always have a smaller index than their children.
    for (size_t r = 1; r < rows.size(); r++) {
        Row& row = rows[r];
        if (row.parent < 0 || row.commits.empty()) continue;
        Row& par = rows[row.parent];
        if (row.forkFrom != par.commits.back()) continue;
        int splitting = 0;
        for (int k : par.children) splitting += rows[k].forkFrom == row.forkFrom;
        if (splitting != 1) continue;

        int into = row.parent;
        par.commits.insert(par.commits.end(), row.commits.begin(), row.commits.end());
        for (const std::string& c : row.commits) rowOf[c] = into;
        par.children.erase(std::find(par.children.begin(), par.children.end(),
                                     static_cast<int>(r)));
        for (int k : row.children) {
            rows[k].parent = into;
            par.children.push_back(k);
        }
        row = Row{};  // now empty; removed below
    }

    // Drop the empty rows and renumber everything.
    std::map<int, int> newIndex;
    std::vector<Row> kept;
    for (size_t r = 0; r < rows.size(); r++) {
        if (rows[r].commits.empty()) continue;
        newIndex[static_cast<int>(r)] = static_cast<int>(kept.size());
        kept.push_back(rows[r]);
    }
    for (Row& row : kept) {
        if (row.parent >= 0) row.parent = newIndex.at(row.parent);
        for (int& k : row.children) k = newIndex.at(k);
    }
    for (auto& entry : rowOf) entry.second = newIndex.at(entry.second);
    rows = kept;
}

// Fills `rowOf` (commit id -> row index) as it goes.
std::vector<Row> buildRows(const Repo& repo, const GraphExtras& extras,
                           std::map<std::string, int>& rowOf) {
    std::vector<Row> rows;
    for (const std::string& tip : rowTips(repo, extras)) {
        addRow(repo, tip, rows, rowOf);
    }
    // A merged branch may have no label left (e.g. after pull + push, main
    // and origin/main both sit on the merge commit). Its commits are still
    // history, so give each undrawn second parent a row of its own.
    for (size_t r = 0; r < rows.size(); r++) {           // rows can grow here
        for (size_t i = 0; i < rows[r].commits.size(); i++) {
            const Commit& c = repo.commits.at(rows[r].commits[i]);
            if (c.parents.size() > 1) addRow(repo, c.parents[1], rows, rowOf);
        }
    }
    joinStraightRows(rows, rowOf);
    return rows;
}

// Each row goes right under its parent. Children that fork further right
// go first, so the vertical lines of later rows never cross a commit.
void orderRows(const std::vector<Row>& rows, int index, std::map<std::string, int>& depth,
               std::vector<int>& out) {
    out.push_back(index);
    std::vector<int> kids = rows[index].children;
    std::stable_sort(kids.begin(), kids.end(), [&](int a, int b) {
        return depth[rows[a].forkFrom] > depth[rows[b].forkFrom];
    });
    for (int k : kids) orderRows(rows, k, depth, out);
}

// --- Step 4: painting ----------------------------------------------------
// A vertical line piece; crossing a horizontal line makes "┼".
void putVertical(Line& line, int col) {
    if (col >= static_cast<int>(line.size()) || line[col].glyph == " ") {
        put(line, col, "│");
    } else if (line[col].glyph == "─") {
        put(line, col, "┼");
    }
}

void putHorizontal(Line& line, int col) {
    if (col >= static_cast<int>(line.size()) || line[col].glyph == " ") {
        put(line, col, "─");
    } else if (line[col].glyph == "│") {
        put(line, col, "┼");
    }
}

struct Layout {
    int minDepth = 0;  // commits shallower than this are hidden
    int offset = 0;    // room for "... ── " when commits are hidden
    int col(int depth) const { return offset + (depth - minDepth) * kStep; }
};

std::string toString(const Line& line, bool useColor) {
    int end = static_cast<int>(line.size());
    while (end > 0 && line[end - 1].glyph == " ") end--;  // trim right
    // Only switch colors where they change, not on every character.
    std::string out;
    const char* current = nullptr;
    for (int i = 0; i < end; i++) {
        const char* want = useColor ? line[i].color : nullptr;
        if (want != current) {
            if (current) out += color::kReset;
            if (want) out += want;
            current = want;
        }
        out += line[i].glyph;
    }
    if (current) out += color::kReset;
    return out;
}

}  // namespace

std::vector<std::string> drawGraph(const Repo& repo, bool useColor, const GraphExtras& extras) {
    std::map<std::string, int> depth;
    for (const auto& entry : repo.commits) depthOf(repo, entry.first, depth);

    std::map<std::string, int> rowOf;
    std::vector<Row> rows = buildRows(repo, extras, rowOf);
    if (rows.empty()) return {};

    std::vector<int> order;
    for (int i = 0; i < static_cast<int>(rows.size()); i++) {
        if (rows[i].parent == -1) orderRows(rows, i, depth, order);
    }

    Layout layout;
    int maxDepth = 0;
    for (const Row& r : rows) {
        for (const std::string& c : r.commits) maxDepth = std::max(maxDepth, depth[c]);
    }
    layout.minDepth = std::max(0, maxDepth - (kMaxShownDepths - 1));
    layout.offset = layout.minDepth > 0 ? 7 : 0;  // "... ── " is 7 wide

    std::vector<Line> lines;
    std::map<int, int> lineOfRow;  // row index -> its line in `lines`

    for (int r : order) {
        const Row& row = rows[r];
        if (!lines.empty()) lines.push_back(Line{});  // gap for the "│" line

        // Labels for branches pointing at the middle of this row go on
        // lines above it, so they don't push the commits out of line.
        std::vector<Line> labelLines;
        for (size_t i = 0; i + 1 < row.commits.size(); i++) {
            std::vector<Piece> pieces = labelPieces(repo, row.commits[i], extras);
            if (pieces.empty() || depth[row.commits[i]] < layout.minDepth) continue;
            int col = layout.col(depth[row.commits[i]]);
            int width = piecesWidth(pieces);
            size_t li = 0;
            while (li < labelLines.size() && !isBlank(labelLines[li], col - 1, col + width + 1)) li++;
            if (li == labelLines.size()) labelLines.push_back(Line{});
            putPieces(labelLines[li], col, pieces);
        }
        for (auto it = labelLines.rbegin(); it != labelLines.rend(); ++it) lines.push_back(*it);

        Line line;
        int prevEnd = -1;  // last column used so far on this line
        bool forkShown = !row.forkFrom.empty() && depth[row.forkFrom] >= layout.minDepth;
        if (forkShown) {
            prevEnd = layout.col(depth[row.forkFrom]) + 1;
            put(line, prevEnd, "└");
        }
        for (const std::string& id : row.commits) {
            if (depth[id] < layout.minDepth) continue;
            int col = layout.col(depth[id]);
            if (prevEnd < 0) {
                bool hidden = depth[row.commits.front()] < layout.minDepth ||
                              (!row.forkFrom.empty() && !forkShown);
                if (hidden) {
                    putText(line, col - 7, "...", color::kDim);
                    prevEnd = col - 5;
                }
            }
            if (prevEnd >= 0) {
                bool joinsFork = forkShown && line[prevEnd].glyph == "└";
                putDashes(line, prevEnd + 1, col, joinsFork);
            }
            putText(line, col, id, extras.highlight.count(id) ? color::kGreen : nullptr);
            prevEnd = col + 3;
        }
        if (prevEnd < 0) {  // every commit in this row is hidden
            putText(line, 0, "...", color::kDim);
            prevEnd = 2;
        }
        std::vector<Piece> tip = labelPieces(repo, row.commits.back(), extras);
        putPieces(line, prevEnd + 4, tip);

        lineOfRow[r] = static_cast<int>(lines.size());
        lines.push_back(line);
    }

    // Vertical lines from each fork point down to the row that splits off.
    for (int r : order) {
        const Row& row = rows[r];
        if (row.parent < 0 || depth[row.forkFrom] < layout.minDepth) continue;
        int col = layout.col(depth[row.forkFrom]) + 1;
        for (int l = lineOfRow[row.parent] + 1; l < lineOfRow[r]; l++) {
            Line& line = lines[l];
            if (col >= static_cast<int>(line.size()) || line[col].glyph == " ") {
                put(line, col, "│");
            } else if (line[col].glyph == "└") {
                put(line, col, "├");  // two branches split from one commit
            }
        }
    }

    // Merge commits: a line from the second parent to the merge commit.
    // It runs along the gap line next to the second parent's row:
    //   merge row above:  ┌──┘        merge row below:  └──┐
    for (const auto& [id, row] : rowOf) {
        const Commit& c = repo.commits.at(id);
        if (c.parents.size() < 2) continue;
        const std::string& theirs = c.parents[1];
        auto other = rowOf.find(theirs);
        if (other == rowOf.end() || other->second == row) continue;
        if (depth[id] < layout.minDepth || depth[theirs] < layout.minDepth) continue;

        int mergeCol = layout.col(depth[id]) + 1;
        int theirsCol = layout.col(depth[theirs]) + 1;
        int mergeLine = lineOfRow[row];
        int theirsLine = lineOfRow[other->second];
        bool mergeAbove = mergeLine < theirsLine;
        int corner = mergeAbove ? theirsLine - 1 : theirsLine + 1;

        put(lines[corner], theirsCol, mergeAbove ? "┌" : "└");
        for (int col = theirsCol + 1; col < mergeCol; col++) putHorizontal(lines[corner], col);
        put(lines[corner], mergeCol, mergeAbove ? "┘" : "┐");
        int from = mergeAbove ? mergeLine + 1 : corner + 1;
        int to = mergeAbove ? corner : mergeLine;
        for (int l = from; l < to; l++) putVertical(lines[l], mergeCol);
    }

    std::vector<std::string> out;
    for (const Line& line : lines) out.push_back(toString(line, useColor));
    return out;
}
