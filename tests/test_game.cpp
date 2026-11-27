// Git Quest - tests for levels and the game loop.
// These play the game by feeding in lines, exactly as a player would.

#include "game.hpp"
#include "test_util.hpp"

namespace {

void play(Game& g, const std::vector<std::string>& lines) {
    for (const auto& line : lines) {
        handleInput(g, line);
    }
}

void game_starts_on_level_1() {
    Game g = newGame();
    assert(g.current == 0);
    assert(!g.repo.initialized);
    assert(contains(levelTitle(g), "Level 1/7: Init"));
}

void level1_needs_init_then_status() {
    Game g = newGame();
    handleInput(g, "git init");
    assert(!g.waitingForNext);  // init alone isn't enough
    handleInput(g, "git status");
    assert(g.waitingForNext);
    assert(g.tone == Tone::Success);
    assert(contains(g.message, "Level complete!"));
}

void enter_moves_to_next_level() {
    Game g = newGame();
    play(g, {"git init", "git status", ""});
    assert(g.current == 1);
    assert(!g.waitingForNext);
    assert(g.repo.initialized);  // level 2 setup ran
    assert(g.repo.commits.empty());
}

void level2_needs_a_commit() {
    Game g = newGame();
    startLevel(g, 1);
    play(g, {"edit hello.txt", "git add hello.txt"});
    assert(!g.waitingForNext);
    handleInput(g, "git commit -m \"first\"");
    assert(g.waitingForNext);
}

void level3_needs_three_commits_then_log() {
    Game g = newGame();
    startLevel(g, 2);
    assert(g.repo.commits.size() == 1);  // setup made one
    handleInput(g, "git log");
    assert(!g.waitingForNext);  // too early
    play(g, {"edit readme.txt", "git add .", "git commit -m two",
             "edit readme.txt", "git add .", "git commit -m three"});
    assert(!g.waitingForNext);  // still needs git log
    handleInput(g, "git log");
    assert(g.waitingForNext);
}

void level3_goal_counts_down() {
    Game g = newGame();
    startLevel(g, 2);
    const Level& level = g.levels[2];
    assert(contains(currentGoal(level, g.repo), "Make 2 more commits (1/3"));
    play(g, {"edit a", "git add a", "git commit -m two"});
    assert(contains(currentGoal(level, g.repo), "Make 1 more commit (2/3"));
    play(g, {"edit a", "git add a", "git commit -m three"});
    assert(contains(currentGoal(level, g.repo), "Now view the history"));
    handleInput(g, "goal");  // the goal command shows the live text too
    assert(contains(g.message, "Now view the history"));
    handleInput(g, "reset");
    assert(contains(currentGoal(level, g.repo), "Make 2 more commits"));
}

void levels_without_live_goal_keep_fixed_text() {
    Game g = newGame();
    assert(currentGoal(g.levels[0], g.repo) == g.levels[0].goal);
}

const std::vector<std::string> kCommitHere = {"edit app.txt", "git add app.txt",
                                              "git commit -m work"};

void play(Game& g, std::vector<std::string> a, const std::vector<std::string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    play(g, a);
}

void level4_goal_walks_through_steps() {
    Game g = newGame();
    startLevel(g, 3);
    const Level& level = g.levels[3];
    auto goal = [&] { return currentGoal(level, g.repo); };
    assert(contains(goal(), "Step 1/4"));
    handleInput(g, "git branch feature");
    assert(contains(goal(), "Step 2/4"));
    handleInput(g, "git switch feature");
    assert(contains(goal(), "Step 3/4"));
    play(g, kCommitHere);
    assert(contains(goal(), "Step 4/4: switch back"));
    handleInput(g, "git switch main");
    assert(contains(goal(), "Step 4/4: make a commit on `main`"));
    assert(!g.finished);
    play(g, kCommitHere);
    assert(g.waitingForNext);
}

void level4_needs_commits_on_both_branches() {
    Game g = newGame();
    startLevel(g, 3);
    play(g, {"git switch -c feature"}, kCommitHere);
    play(g, {"git switch main"});
    assert(!g.waitingForNext);  // main has nothing of its own yet
    play(g, kCommitHere);
    assert(g.waitingForNext);
}

void level4_order_doesnt_matter() {
    Game g = newGame();
    startLevel(g, 3);
    play(g, {"git branch feature"}, kCommitHere);  // commit on main first
    play(g, {"git checkout feature"}, kCommitHere);
    assert(g.waitingForNext);
}

void level5_starts_with_two_branches_to_merge() {
    Game g = newGame();
    startLevel(g, 4);
    assert(g.repo.head == "main");
    assert(g.repo.branches.count("hotfix") && g.repo.branches.count("feature"));
    assert(g.repo.workdir.count("login.txt") == 0);  // feature's file isn't on main yet
}

void level5_fast_forward_then_merge_commit() {
    Game g = newGame();
    startLevel(g, 4);
    const Level& level = g.levels[4];
    assert(contains(currentGoal(level, g.repo), "Step 1/2"));
    handleInput(g, "git merge hotfix");
    assert(contains(g.message, "Fast-forward"));
    assert(contains(currentGoal(level, g.repo), "Step 2/2: merge `feature`"));
    assert(!g.waitingForNext);
    handleInput(g, "git merge feature");
    assert(g.waitingForNext);
    assert(contains(g.message, "TWO parents"));
    assert(g.repo.workdir.count("login.txt") == 1);
    assert(contains(g.repo.workdir.at("app.txt"), "fixed a crash"));
}

void level5_other_order_also_works() {
    Game g = newGame();
    startLevel(g, 4);
    handleInput(g, "git merge feature");  // this one fast-forwards now
    assert(contains(g.message, "Fast-forward"));
    assert(contains(currentGoal(g.levels[4], g.repo), "now merge `hotfix`"));
    handleInput(g, "git merge hotfix");
    assert(g.waitingForNext);
}

void level5_reminds_you_to_be_on_main() {
    Game g = newGame();
    startLevel(g, 4);
    handleInput(g, "git switch feature");
    assert(contains(currentGoal(g.levels[4], g.repo), "Switch back to `main`"));
}

const std::string kYourUrl = "https://example.com/you/project.git";
const std::string kTeamUrl = "https://example.com/team/project.git";

void level6_add_remote_then_push() {
    Game g = newGame();
    startLevel(g, 5);
    const Level& level = g.levels[5];
    assert(g.repo.server.exists && g.repo.server.commits.empty());
    assert(contains(currentGoal(level, g.repo), "Step 1/2"));
    handleInput(g, "git push");
    assert(g.tone == Tone::Error);  // no remote yet
    handleInput(g, "git remote add origin " + kYourUrl);
    assert(contains(currentGoal(level, g.repo), "Step 2/2"));
    handleInput(g, "git push -u origin main");
    assert(g.waitingForNext);
    assert(g.repo.server.branches.at("main") == g.repo.branches.at("main"));
}

void level6_wrong_url_is_explained() {
    Game g = newGame();
    startLevel(g, 5);
    handleInput(g, "git remote add origin https://example.com/typo.git");
    assert(g.tone == Tone::Error && contains(g.message, kYourUrl));
}

// Clones and makes your own commit, which makes the teammate push.
void cloneAndCommit(Game& g) {
    play(g, {"git clone " + kTeamUrl, "edit about.txt", "git add about.txt"});
    handleInput(g, "git commit -m \"Add about page\"");
}

void level7_teammate_pushes_after_your_commit() {
    Game g = newGame();
    startLevel(g, 6);
    const Level& level = g.levels[6];
    assert(!g.repo.initialized && g.repo.server.commits.size() == 2);
    assert(contains(currentGoal(level, g.repo), "Step 1/4"));
    handleInput(g, "git clone " + kTeamUrl);
    assert(g.repo.commits.size() == 2);
    assert(contains(currentGoal(level, g.repo), "Step 2/4"));
    play(g, {"edit about.txt", "git add about.txt"});
    handleInput(g, "git commit -m mine");
    assert(contains(g.message, "teammate pushed"));
    assert(g.repo.server.commits.size() == 3);
    assert(contains(currentGoal(level, g.repo), "Step 3/4"));
}

void level7_push_rejected_then_pull_then_push() {
    Game g = newGame();
    startLevel(g, 6);
    cloneAndCommit(g);
    handleInput(g, "git push");
    assert(g.tone == Tone::Error && contains(g.message, "Rejected"));
    handleInput(g, "git pull");
    assert(g.tone == Tone::Normal && contains(g.message, "TWO parents"));
    assert(g.repo.workdir.count("contact.txt") == 1);  // teammate's file arrived
    assert(contains(currentGoal(g.levels[6], g.repo), "Step 4/4"));
    assert(!g.finished);
    handleInput(g, "git push");
    assert(g.finished);
}

void level7_fetch_then_merge_also_works() {
    Game g = newGame();
    startLevel(g, 6);
    cloneAndCommit(g);
    play(g, {"git fetch", "git merge origin/main", "git push"});
    assert(g.finished);
}

void level7_teammate_pushes_only_once() {
    Game g = newGame();
    startLevel(g, 6);
    cloneAndCommit(g);
    play(g, {"git pull", "edit more.txt", "git add more.txt", "git commit -m more"});
    assert(g.repo.server.commits.size() == 3);  // no second teammate commit
}

void beating_last_level_finishes_game() {
    Game g = newGame();
    startLevel(g, 6);
    cloneAndCommit(g);
    play(g, {"git pull", "git push"});
    assert(g.finished);
    assert(!g.waitingForNext);
    assert(contains(levelTitle(g), "free play"));
    handleInput(g, "edit a");  // commands still work afterwards
    assert(g.tone == Tone::Normal);
}

void full_playthrough() {
    Game g = newGame();
    play(g, {"git init", "git status", "",
             "edit hello.txt", "git add hello.txt", "git commit -m hi", "",
             "edit x", "git add x", "git commit -m 2",
             "edit x", "git add x", "git commit -m 3", "git log", "",
             "git switch -c feature", "edit f", "git add f", "git commit -m f",
             "git switch main", "edit m", "git add m", "git commit -m m", "",
             "git merge hotfix", "git merge feature", "",
             "git remote add origin " + kYourUrl, "git push", ""});
    cloneAndCommit(g);
    play(g, {"git pull", "git push"});
    assert(g.current == 6);
    assert(g.finished);
}

void hints_come_one_at_a_time() {
    Game g = newGame();
    handleInput(g, "hint");
    assert(contains(g.message, "Hint 1/3"));
    handleInput(g, "hint");
    assert(contains(g.message, "Hint 2/3"));
    play(g, {"hint", "hint"});  // asking past the last repeats it
    assert(contains(g.message, "Hint 3/3"));
}

void reset_restores_level_start() {
    Game g = newGame();
    startLevel(g, 1);
    play(g, {"edit junk.txt", "git add junk.txt", "hint"});
    handleInput(g, "reset");
    assert(g.repo.workdir.empty());
    assert(g.repo.staged.empty());
    assert(g.hintsShown == 0);
    assert(g.current == 1);
}

void help_goal_and_quit() {
    Game g = newGame();
    handleInput(g, "help");
    assert(contains(g.message, "git commit -m"));
    handleInput(g, "goal");
    assert(contains(g.message, "Goal:"));
    handleInput(g, "quit");
    assert(g.quit);
}

void wrong_commands_are_friendly_errors() {
    Game g = newGame();
    handleInput(g, "gti init");
    assert(g.tone == Tone::Error);
    assert(contains(g.message, "help"));
    handleInput(g, "git commit -m nope");
    assert(g.tone == Tone::Error);
    assert(contains(g.message, "git init"));
}

void failed_command_never_wins() {
    Game g = newGame();
    handleInput(g, "git status");  // fails: not a repo yet
    assert(!g.waitingForNext);
}

}  // namespace

int runGameTests() {
    int passed = 0;
    std::cout << "Game and level tests:\n";
    RUN(game_starts_on_level_1);
    RUN(level1_needs_init_then_status);
    RUN(enter_moves_to_next_level);
    RUN(level2_needs_a_commit);
    RUN(level3_needs_three_commits_then_log);
    RUN(level3_goal_counts_down);
    RUN(levels_without_live_goal_keep_fixed_text);
    RUN(level4_goal_walks_through_steps);
    RUN(level4_needs_commits_on_both_branches);
    RUN(level4_order_doesnt_matter);
    RUN(level5_starts_with_two_branches_to_merge);
    RUN(level5_fast_forward_then_merge_commit);
    RUN(level5_other_order_also_works);
    RUN(level5_reminds_you_to_be_on_main);
    RUN(level6_add_remote_then_push);
    RUN(level6_wrong_url_is_explained);
    RUN(level7_teammate_pushes_after_your_commit);
    RUN(level7_push_rejected_then_pull_then_push);
    RUN(level7_fetch_then_merge_also_works);
    RUN(level7_teammate_pushes_only_once);
    RUN(beating_last_level_finishes_game);
    RUN(full_playthrough);
    RUN(hints_come_one_at_a_time);
    RUN(reset_restores_level_start);
    RUN(help_goal_and_quit);
    RUN(wrong_commands_are_friendly_errors);
    RUN(failed_command_never_wins);
    return passed;
}
