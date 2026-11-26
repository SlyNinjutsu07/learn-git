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
    assert(contains(levelTitle(g), "Level 1/3: Init"));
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
    assert(!g.finished);  // too early
    play(g, {"edit readme.txt", "git add .", "git commit -m two",
             "edit readme.txt", "git add .", "git commit -m three"});
    assert(!g.finished);  // still needs git log
    handleInput(g, "git log");
    assert(g.finished);   // level 3 is the last level for now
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

void beating_last_level_finishes_game() {
    Game g = newGame();
    startLevel(g, 2);
    play(g, {"edit a", "git add a", "git commit -m 2",
             "edit a", "git add a", "git commit -m 3", "git log"});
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
             "edit x", "git add x", "git commit -m 3", "git log"});
    assert(g.current == 2);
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
    RUN(beating_last_level_finishes_game);
    RUN(full_playthrough);
    RUN(hints_come_one_at_a_time);
    RUN(reset_restores_level_start);
    RUN(help_goal_and_quit);
    RUN(wrong_commands_are_friendly_errors);
    RUN(failed_command_never_wins);
    return passed;
}
