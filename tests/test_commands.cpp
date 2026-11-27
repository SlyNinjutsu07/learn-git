// Git Quest - tests for the command parser.

#include "commands.hpp"
#include "test_util.hpp"

namespace {

void tokenize_splits_on_spaces() {
    auto w = tokenize("  git   add  a.txt ");
    assert(w.size() == 3);
    assert(w[0] == "git" && w[1] == "add" && w[2] == "a.txt");
}

void tokenize_keeps_quoted_text_together() {
    auto w = tokenize("git commit -m \"my first commit\"");
    assert(w.size() == 4);
    assert(w[3] == "my first commit");
    auto single = tokenize("git commit -m 'single quotes'");
    assert(single[3] == "single quotes");
}

void typed_commands_drive_the_repo() {
    Repo r;
    assert(runCommand(r, "git init").ok);
    assert(runCommand(r, "edit hello.txt").ok);
    assert(runCommand(r, "git add hello.txt").ok);
    assert(runCommand(r, "git commit -m \"first\"").ok);
    assert(r.commits.size() == 1);
    assert(r.commits.at(headCommitId(r)).message == "first");
}

void unquoted_commit_message_is_joined() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "git add a.txt");
    assert(runCommand(r, "git commit -m two words").ok);
    assert(r.commits.at(headCommitId(r)).message == "two words");
}

void repeated_edit_makes_a_new_change() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "git add a.txt");
    runCommand(r, "git commit -m one");
    assert(runCommand(r, "edit a.txt").ok);
    assert(r.workdir.at("a.txt") == "line 1\nline 2\n");
    assert(runCommand(r, "git add a.txt").ok);  // so it can be staged again
}

void edit_with_text_sets_contents() {
    Repo r;
    runCommand(r, "edit notes.txt hello world");
    assert(r.workdir.at("notes.txt") == "hello world\n");
}

void add_several_files_at_once() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "edit b.txt");
    assert(runCommand(r, "git add a.txt b.txt").ok);
    assert(r.staged.size() == 2);
}

void bad_input_gives_helpful_errors() {
    Repo r;
    Result unknown = runCommand(r, "dance");
    assert(!unknown.ok && contains(unknown.message, "Unknown command"));
    assert(!runCommand(r, "git").ok);
    assert(!runCommand(r, "git frobnicate").ok);
    runCommand(r, "git init");
    Result noFlag = runCommand(r, "git commit oops");
    assert(!noFlag.ok && contains(noFlag.message, "-m"));
    assert(runCommand(r, "   ").ok);  // blank line is fine, does nothing
}

void branch_and_switch_commands() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "git add a.txt");
    runCommand(r, "git commit -m first");
    assert(runCommand(r, "git branch feature").ok);
    assert(contains(runCommand(r, "git branch").message, "* main"));
    assert(runCommand(r, "git switch feature").ok && r.head == "feature");
    assert(runCommand(r, "git checkout main").ok && r.head == "main");
    assert(runCommand(r, "git switch -c two").ok && r.head == "two");
    assert(runCommand(r, "git checkout -b three").ok && r.head == "three");
    assert(!runCommand(r, "git switch -b wrongflag").ok);  // -b is for checkout
    assert(!runCommand(r, "git branch a b").ok);
}

void merge_command_forms() {
    Repo r;
    runCommand(r, "git init");
    runCommand(r, "edit a.txt");
    runCommand(r, "git add a.txt");
    runCommand(r, "git commit -m first");
    runCommand(r, "git switch -c feature");
    runCommand(r, "edit f.txt");
    runCommand(r, "git add f.txt");
    runCommand(r, "git commit -m f");
    runCommand(r, "git switch main");
    runCommand(r, "edit a.txt");
    runCommand(r, "git add a.txt");
    runCommand(r, "git commit -m second");
    assert(!runCommand(r, "git merge").ok);
    assert(runCommand(r, "git merge feature -m \"join them\"").ok);
    assert(r.commits.at(headCommitId(r)).message == "join them");
}

}  // namespace

int runCommandTests() {
    int passed = 0;
    std::cout << "Command tests:\n";
    RUN(tokenize_splits_on_spaces);
    RUN(tokenize_keeps_quoted_text_together);
    RUN(typed_commands_drive_the_repo);
    RUN(unquoted_commit_message_is_joined);
    RUN(repeated_edit_makes_a_new_change);
    RUN(edit_with_text_sets_contents);
    RUN(add_several_files_at_once);
    RUN(bad_input_gives_helpful_errors);
    RUN(branch_and_switch_commands);
    RUN(merge_command_forms);
    return passed;
}
