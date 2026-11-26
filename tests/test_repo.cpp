// Git Quest - unit tests for the repo model.
// Each test is a small function using assert. The runner prints one
// line per test so you can see what's covered.

#include <cassert>
#include <cctype>
#include <iostream>
#include <set>

#include "repo.hpp"

namespace {

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// A repo with `git init` already run.
Repo freshRepo() {
    Repo r;
    init(r);
    return r;
}

// Write a file, stage it and commit it in one go.
std::string commitFile(Repo& r, const std::string& file, const std::string& content,
                       const std::string& msg) {
    writeFile(r, file, content);
    assert(add(r, file).ok);
    assert(commit(r, msg).ok);
    return headCommitId(r);
}

// --- init -------------------------------------------------------------
void init_works_once() {
    Repo r;
    assert(!r.initialized);
    assert(init(r).ok);
    assert(r.initialized);
    assert(!init(r).ok);  // second init is an error
}

void commands_need_init() {
    Repo r;
    writeFile(r, "a.txt", "hi");  // files are allowed before init
    assert(!add(r, "a.txt").ok);
    assert(!commit(r, "msg").ok);
    assert(!log(r).ok);
    assert(!status(r).ok);
}

// --- add --------------------------------------------------------------
void add_stages_a_file() {
    Repo r = freshRepo();
    writeFile(r, "a.txt", "hi");
    assert(add(r, "a.txt").ok);
    assert(r.staged.at("a.txt") == "hi");
}

void add_missing_file_fails() {
    Repo r = freshRepo();
    Result res = add(r, "ghost.txt");
    assert(!res.ok);
    assert(contains(res.message, "ghost.txt"));
}

void add_unchanged_file_fails() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "hi", "first");
    assert(!add(r, "a.txt").ok);  // already committed, nothing new
}

void add_dot_stages_only_changes() {
    Repo r = freshRepo();
    commitFile(r, "old.txt", "same", "first");
    writeFile(r, "new.txt", "x");
    writeFile(r, "b.txt", "y");
    assert(add(r, ".").ok);
    assert(r.staged.size() == 2);
    assert(r.staged.count("old.txt") == 0);
    assert(!add(r, ".").ok);  // nothing left to add
}

// --- commit -----------------------------------------------------------
void empty_commit_fails() {
    Repo r = freshRepo();
    Result res = commit(r, "nothing here");
    assert(!res.ok);
    assert(contains(res.message, "git add"));
    assert(r.commits.empty());
}

void commit_needs_message() {
    Repo r = freshRepo();
    writeFile(r, "a.txt", "hi");
    add(r, "a.txt");
    assert(!commit(r, "").ok);
}

void first_commit_has_no_parent() {
    Repo r = freshRepo();
    std::string id = commitFile(r, "a.txt", "hi", "first");
    const Commit& c = r.commits.at(id);
    assert(c.parents.empty());
    assert(c.message == "first");
    assert(c.files.at("a.txt") == "hi");
}

void second_commit_points_to_first() {
    Repo r = freshRepo();
    std::string first = commitFile(r, "a.txt", "hi", "first");
    std::string second = commitFile(r, "b.txt", "yo", "second");
    const Commit& c = r.commits.at(second);
    assert(c.parents.size() == 1);
    assert(c.parents[0] == first);
}

void commit_moves_branch_and_clears_stage() {
    Repo r = freshRepo();
    std::string id = commitFile(r, "a.txt", "hi", "first");
    assert(r.branches.at("main") == id);
    assert(r.staged.empty());
}

void snapshot_keeps_older_files() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "v1", "first");
    std::string id = commitFile(r, "b.txt", "new", "second");
    const Commit& c = r.commits.at(id);
    assert(c.files.at("a.txt") == "v1");  // carried over
    assert(c.files.at("b.txt") == "new");
}

void ids_are_4_hex_and_unique() {
    Repo r = freshRepo();
    std::set<std::string> seen;
    for (int i = 0; i < 50; i++) {
        std::string id = commitFile(r, "a.txt", std::to_string(i), "same message");
        assert(id.size() == 4);
        for (char ch : id) {
            assert(std::isxdigit(static_cast<unsigned char>(ch)));
        }
        assert(seen.insert(id).second);  // never seen before
    }
}

// --- log and status ---------------------------------------------------
void log_lists_newest_first() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    commitFile(r, "a.txt", "2", "second");
    std::string out = log(r).message;
    assert(out.find("second") < out.find("first"));
    assert(contains(out, "HEAD -> main"));
}

void log_with_no_commits_fails() {
    Repo r = freshRepo();
    assert(!log(r).ok);
}

void status_shows_each_section() {
    Repo r = freshRepo();
    commitFile(r, "tracked.txt", "v1", "first");
    writeFile(r, "tracked.txt", "v2");  // modified, not staged
    writeFile(r, "staged.txt", "s");
    add(r, "staged.txt");               // new file, staged
    writeFile(r, "loose.txt", "u");     // untracked
    std::string out = status(r).message;
    assert(contains(out, "Changes to be committed"));
    assert(contains(out, "new file:  staged.txt"));
    assert(contains(out, "not staged"));
    assert(contains(out, "modified:  tracked.txt"));
    assert(contains(out, "Untracked"));
    assert(contains(out, "loose.txt"));
}

void status_clean_after_commit() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "hi", "first");
    assert(contains(status(r).message, "working tree clean"));
}

}  // namespace

#define RUN(test)                              \
    do {                                       \
        test();                                \
        std::cout << "  PASS  " #test "\n";    \
        passed++;                              \
    } while (0)

int main() {
    int passed = 0;
    std::cout << "Repo model tests:\n";
    RUN(init_works_once);
    RUN(commands_need_init);
    RUN(add_stages_a_file);
    RUN(add_missing_file_fails);
    RUN(add_unchanged_file_fails);
    RUN(add_dot_stages_only_changes);
    RUN(empty_commit_fails);
    RUN(commit_needs_message);
    RUN(first_commit_has_no_parent);
    RUN(second_commit_points_to_first);
    RUN(commit_moves_branch_and_clears_stage);
    RUN(snapshot_keeps_older_files);
    RUN(ids_are_4_hex_and_unique);
    RUN(log_lists_newest_first);
    RUN(log_with_no_commits_fails);
    RUN(status_shows_each_section);
    RUN(status_clean_after_commit);
    std::cout << "all tests passed (" << passed << ")\n";
    return 0;
}
