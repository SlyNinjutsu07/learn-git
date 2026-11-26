// Git Quest - tests for the screen drawing (colors off so text is plain).

#include "commands.hpp"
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
    assert(contains(h, "(main) <- HEAD"));
    assert(contains(h, "\"c2\""));  // latest message shown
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
    RUN(goal_line_shown_only_when_given);
    RUN(files_panel_shows_workdir_and_stage);
    RUN(colors_appear_only_when_on);
    return passed;
}
