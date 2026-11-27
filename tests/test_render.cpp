// Git Quest - tests for the screen drawing (colors off so text is plain).

#include "commands.hpp"
#include "graph.hpp"
#include "render.hpp"
#include "test_util.hpp"

namespace {

RenderOptions plain() {
    RenderOptions o;
    o.color = false;
    return o;
}

void screen_before_init_says_so() {
    Repo r;
    std::string out = renderScreen(r, "Free play", "", plain());
    assert(contains(out, "Free play"));
    assert(contains(out, "git init"));
}

void history_is_oldest_to_newest_with_head_label() {
    Repo r;
    runCommand(r, "git init");
    std::string ids[3];
    for (int i = 0; i < 3; i++) {
        runCommand(r, "edit a.txt");
        runCommand(r, "git add a.txt");
        runCommand(r, "git commit -m c" + std::to_string(i));
        ids[i] = headCommitId(r);
    }
    std::string h = renderHistory(r, plain());
    assert(contains(h, ids[0] + " ── " + ids[1] + " ── " + ids[2]));
    assert(contains(h, "(HEAD -> main)"));
    assert(contains(h, "HEAD: main at " + ids[2] + "  \"c2\""));
}

void long_history_is_shortened() {
    Repo r;
    runCommand(r, "git init");
    std::string first;
    for (int i = 0; i < 10; i++) {
        runCommand(r, "edit a.txt");
        runCommand(r, "git add a.txt");
        runCommand(r, "git commit -m c");
        if (i == 0) first = headCommitId(r);
    }
    std::string h = renderHistory(r, plain());
    assert(contains(h, "..."));
    assert(!contains(h, first));
}

// Makes a commit on whatever branch is checked out.
void commitHere(Repo& r, const std::string& msg) {
    runCommand(r, "edit f.txt");
    runCommand(r, "git add f.txt");
    runCommand(r, "git commit -m " + msg);
}

std::vector<std::string> graphLines(const Repo& r) {
    return drawGraph(r, false);
}

void fork_is_drawn_below_the_split_commit() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    std::string a = headCommitId(r);
    commitHere(r, "b");
    std::string b = headCommitId(r);
    runCommand(r, "git switch -c feature");
    commitHere(r, "c");
    std::string c = headCommitId(r);
    runCommand(r, "git switch main");
    commitHere(r, "d");
    std::string d = headCommitId(r);

    auto g = graphLines(r);
    assert(g.size() == 3);
    assert(g[0] == a + " ── " + b + " ── " + d + "   (HEAD -> main)");
    assert(g[1] == "         │");
    assert(g[2] == "         └───── " + c + "   (feature)");
}

void new_branch_shares_the_label() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git branch feature");
    auto g = graphLines(r);
    assert(g.size() == 1);
    assert(contains(g[0], "(HEAD -> main, feature)"));
    runCommand(r, "git switch feature");
    assert(contains(graphLines(r)[0], "(HEAD -> feature, main)"));
}

void label_in_middle_goes_above() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    commitHere(r, "b");
    runCommand(r, "git branch old");
    commitHere(r, "c");
    auto g = graphLines(r);
    assert(g.size() == 2);
    assert(g[0] == "        (old)");  // above the second commit
    assert(contains(g[1], "(HEAD -> main)"));
}

void two_branches_from_one_commit() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c x");
    commitHere(r, "x");
    runCommand(r, "git switch main");
    runCommand(r, "git switch -c y");
    commitHere(r, "y");
    auto g = graphLines(r);
    assert(g.size() == 5);
    assert(contains(g[2], "├───── ") && contains(g[2], "(x)"));
    assert(g[3] == " │");
    assert(contains(g[4], "└───── ") && contains(g[4], "(HEAD -> y)"));
}

void merge_commit_joins_the_rows() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c feature");
    runCommand(r, "edit other.txt");
    runCommand(r, "git add other.txt");
    runCommand(r, "git commit -m f");
    runCommand(r, "git switch main");
    commitHere(r, "m");
    assert(runCommand(r, "git merge feature").ok);
    auto g = graphLines(r);
    assert(g.size() == 3);
    // merge commit at depth 2 (col 16); second parent at depth 1 (col 8)
    assert(contains(g[0], "(HEAD -> main)"));
    assert(g[1] == " │       ┌───────┘");
    assert(contains(g[2], "└───── ") && contains(g[2], "(feature)"));
}

void fast_forward_straightens_the_picture() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c feature");
    commitHere(r, "f");
    runCommand(r, "git switch main");
    runCommand(r, "git merge feature");
    auto g = graphLines(r);
    assert(g.size() == 1);  // one straight line again
    assert(contains(g[0], "(HEAD -> main, feature)"));
}

void branch_ahead_of_unmoved_main_is_one_line() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c feature");
    commitHere(r, "f");
    auto g = graphLines(r);
    assert(g.size() == 2);  // no fork: feature just continues main's line
    assert(contains(g[0], "(main)"));             // label above main's commit
    assert(contains(g[1], "(HEAD -> feature)"));
    runCommand(r, "git switch main");
    commitHere(r, "m");     // now main has moved too: a real fork
    assert(graphLines(r).size() == 3);
}

void rebased_branch_is_drawn_straight() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c feature");
    runCommand(r, "edit f.txt x");
    runCommand(r, "git add f.txt");
    runCommand(r, "git commit -m f");
    runCommand(r, "git switch main");
    runCommand(r, "edit m.txt y");
    runCommand(r, "git add m.txt");
    runCommand(r, "git commit -m m");
    runCommand(r, "git switch feature");
    assert(graphLines(r).size() == 3);  // forked before the rebase
    assert(runCommand(r, "git rebase main").ok);
    auto g = graphLines(r);
    assert(g.size() == 2);              // one line (plus main's label above)
    assert(contains(g[1], "(HEAD -> feature)"));
}

void before_picture_sits_above_after_picture() {
    Repo r;
    runCommand(r, "git init");
    commitHere(r, "a");
    runCommand(r, "git switch -c feature");
    runCommand(r, "edit f.txt x");
    runCommand(r, "git add f.txt");
    runCommand(r, "git commit -m f");
    std::string oldId = headCommitId(r);
    runCommand(r, "git switch main");
    runCommand(r, "edit m.txt y");
    runCommand(r, "git add m.txt");
    runCommand(r, "git commit -m m");
    runCommand(r, "git switch feature");
    Repo before = r;
    runCommand(r, "git rebase main");
    std::string newId = headCommitId(r);

    std::string screen = renderScreen(r, "t", "", plain(), &before);
    size_t b = screen.find("Before:"), a = screen.find("After:");
    assert(b != std::string::npos && a != std::string::npos && b < a);
    assert(screen.find(oldId) > b && screen.find(oldId) < a);  // old ID in "Before"
    assert(screen.find(newId) > a);                             // new ID in "After"
    assert(!contains(renderScreen(r, "t", "", plain()), "Before:"));
}

void goal_line_shown_only_when_given() {
    Repo r;
    assert(contains(renderScreen(r, "t", "Do the thing", plain()), "Goal: Do the thing"));
    assert(!contains(renderScreen(r, "t", "", plain()), "Goal:"));
}

void files_panel_shows_workdir_and_stage() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "edit b.txt");
    runCommand(r, "git add b.txt");
    std::string out = renderScreen(r, "t", "", plain());
    assert(contains(out, "Working dir: a.txt  b.txt"));
    assert(contains(out, "Staged:      b.txt"));
}

void colors_appear_only_when_on() {
    Repo r;
    runCommand(r, "git init");
    assert(!contains(renderScreen(r, "t", "", plain()), "\033["));
    RenderOptions color;
    assert(contains(renderScreen(r, "t", "", color), "\033["));
}

}  // namespace

int runRenderTests() {
    int passed = 0;
    std::cout << "Render tests:\n";
    RUN(screen_before_init_says_so);
    RUN(history_is_oldest_to_newest_with_head_label);
    RUN(long_history_is_shortened);
    RUN(fork_is_drawn_below_the_split_commit);
    RUN(new_branch_shares_the_label);
    RUN(label_in_middle_goes_above);
    RUN(two_branches_from_one_commit);
    RUN(merge_commit_joins_the_rows);
    RUN(fast_forward_straightens_the_picture);
    RUN(branch_ahead_of_unmoved_main_is_one_line);
    RUN(rebased_branch_is_drawn_straight);
    RUN(before_picture_sits_above_after_picture);
    RUN(goal_line_shown_only_when_given);
    RUN(files_panel_shows_workdir_and_stage);
    RUN(colors_appear_only_when_on);
    return passed;
}
