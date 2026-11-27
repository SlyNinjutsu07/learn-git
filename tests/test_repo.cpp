// Git Quest - unit tests for the repo model (init, add, commit, log, status).

#include <cctype>
#include <set>

#include "repo.hpp"
#include "test_util.hpp"

namespace {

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

int runRepoTests() {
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
    return passed;
}

// --- branches (Part 5) ------------------------------------------------
namespace {

void branch_needs_a_commit() {
    Repo r = freshRepo();
    assert(!createBranch(r, "feature").ok);
}

void branch_points_at_current_commit() {
    Repo r = freshRepo();
    std::string id = commitFile(r, "a.txt", "1", "first");
    assert(createBranch(r, "feature").ok);
    assert(r.branches.at("feature") == id);
    assert(r.head == "main");  // creating doesn't switch
}

void bad_or_duplicate_branch_names_fail() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    assert(!createBranch(r, "main").ok);
    assert(!createBranch(r, "-oops").ok);
    assert(!createBranch(r, "has space").ok);
    assert(createBranch(r, "fix/typo-2").ok);
}

void commit_moves_only_current_branch() {
    Repo r = freshRepo();
    std::string base = commitFile(r, "a.txt", "1", "first");
    createBranch(r, "feature");
    assert(switchBranch(r, "feature").ok);
    std::string onFeature = commitFile(r, "a.txt", "2", "on feature");
    assert(r.branches.at("feature") == onFeature);
    assert(r.branches.at("main") == base);  // main didn't move
}

void switch_loads_that_branchs_files() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "main version", "first");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "feature version", "change a");
    commitFile(r, "new.txt", "only on feature", "add new");
    assert(switchBranch(r, "main").ok);
    assert(r.workdir.at("a.txt") == "main version");
    assert(r.workdir.count("new.txt") == 0);  // not on main
    assert(switchBranch(r, "feature").ok);
    assert(r.workdir.at("new.txt") == "only on feature");
}

void switch_keeps_untracked_files() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "2", "second");
    writeFile(r, "scratch.txt", "not tracked");
    assert(switchBranch(r, "main").ok);
    assert(r.workdir.at("scratch.txt") == "not tracked");
}

void switch_refuses_to_lose_changes() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "2", "second");
    writeFile(r, "a.txt", "unsaved work");
    Result res = switchBranch(r, "main");
    assert(!res.ok && contains(res.message, "uncommitted"));
    assert(r.head == "feature");
    assert(r.workdir.at("a.txt") == "unsaved work");
}

void switch_to_same_commit_keeps_changes() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    createBranch(r, "feature");
    writeFile(r, "a.txt", "unsaved work");
    assert(switchBranch(r, "feature").ok);  // same commit, nothing to lose
    assert(r.workdir.at("a.txt") == "unsaved work");
}

void switch_errors() {
    Repo r = freshRepo();
    std::string id = commitFile(r, "a.txt", "1", "first");
    assert(!switchBranch(r, "main").ok);     // already on it
    assert(!switchBranch(r, "nope").ok);     // doesn't exist
    assert(contains(switchBranch(r, id).message, "commit ID"));
}

void list_marks_current_branch() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "first");
    createBranch(r, "feature");
    std::string out = listBranches(r).message;
    assert(contains(out, "  feature"));
    assert(contains(out, "* main"));
}

void ancestor_check() {
    Repo r = freshRepo();
    std::string a = commitFile(r, "a.txt", "1", "a");
    std::string b = commitFile(r, "a.txt", "2", "b");
    assert(isAncestor(r, a, b));
    assert(!isAncestor(r, b, a));
    assert(isAncestor(r, a, a));
}

void log_shows_other_branch_labels() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "1", "a");
    createBranch(r, "feature");
    commitFile(r, "a.txt", "2", "b");
    std::string out = log(r).message;
    assert(contains(out, "b  (HEAD -> main)"));
    assert(contains(out, "a  (feature)"));
}

}  // namespace

int runBranchTests() {
    int passed = 0;
    std::cout << "Branch tests:\n";
    RUN(branch_needs_a_commit);
    RUN(branch_points_at_current_commit);
    RUN(bad_or_duplicate_branch_names_fail);
    RUN(commit_moves_only_current_branch);
    RUN(switch_loads_that_branchs_files);
    RUN(switch_keeps_untracked_files);
    RUN(switch_refuses_to_lose_changes);
    RUN(switch_to_same_commit_keeps_changes);
    RUN(switch_errors);
    RUN(list_marks_current_branch);
    RUN(ancestor_check);
    RUN(log_shows_other_branch_labels);
    return passed;
}

// --- merge (Part 6) ---------------------------------------------------
namespace {

// main: a.txt committed. feature: branched off with its own commits.
Repo repoWithFeature() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "base", "base");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "f.txt", "feature work", "feature 1");
    switchBranch(r, "main");
    return r;
}

void fast_forward_moves_label_without_new_commit() {
    Repo r = repoWithFeature();
    size_t before = r.commits.size();
    Result res = merge(r, "feature");
    assert(res.ok && contains(res.message, "Fast-forward"));
    assert(r.commits.size() == before);                 // no new commit
    assert(r.branches.at("main") == r.branches.at("feature"));
    assert(r.workdir.at("f.txt") == "feature work");   // files updated
}

void merge_commit_has_two_parents() {
    Repo r = repoWithFeature();
    std::string mainTip = commitFile(r, "a.txt", "main change", "main 1");
    std::string featureTip = r.branches.at("feature");
    Result res = merge(r, "feature");
    assert(res.ok && contains(res.message, "TWO parents"));
    const Commit& m = r.commits.at(r.branches.at("main"));
    assert(m.parents.size() == 2);
    assert(m.parents[0] == mainTip);     // first parent: where we were
    assert(m.parents[1] == featureTip);  // second parent: what we merged
    assert(m.message == "Merge branch 'feature'");
    assert(r.branches.at("feature") == featureTip);  // feature didn't move
}

void merge_combines_files_from_both_sides() {
    Repo r = repoWithFeature();
    commitFile(r, "a.txt", "main change", "main 1");
    commitFile(r, "m.txt", "only on main", "main 2");
    merge(r, "feature");
    const FileMap& files = r.commits.at(r.branches.at("main")).files;
    assert(files.at("a.txt") == "main change");    // changed on main only
    assert(files.at("m.txt") == "only on main");
    assert(files.at("f.txt") == "feature work");   // added on feature only
    assert(r.workdir == files);                    // working dir matches
}

void merge_takes_their_change_to_shared_file() {
    Repo r = repoWithFeature();
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "changed on feature", "feature 2");
    switchBranch(r, "main");
    commitFile(r, "m.txt", "x", "main 1");
    assert(merge(r, "feature").ok);
    assert(r.workdir.at("a.txt") == "changed on feature");
}

void conflict_is_an_error_and_changes_nothing() {
    Repo r = repoWithFeature();
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "feature version", "feature 2");
    switchBranch(r, "main");
    std::string mainTip = commitFile(r, "a.txt", "main version", "main 1");
    size_t before = r.commits.size();
    Result res = merge(r, "feature");
    assert(!res.ok && contains(res.message, "conflict") && contains(res.message, "a.txt"));
    assert(r.branches.at("main") == mainTip);
    assert(r.commits.size() == before);
    assert(r.workdir.at("a.txt") == "main version");
}

void same_change_on_both_sides_is_fine() {
    Repo r = repoWithFeature();
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "same", "feature 2");
    switchBranch(r, "main");
    commitFile(r, "a.txt", "same", "main 1");
    assert(merge(r, "feature").ok);
}

void merge_errors() {
    Repo r = repoWithFeature();
    assert(!merge(r, "main").ok);   // can't merge into itself
    assert(!merge(r, "nope").ok);
    writeFile(r, "a.txt", "unsaved");
    assert(contains(merge(r, "feature").message, "uncommitted"));
}

void already_up_to_date() {
    Repo r = repoWithFeature();
    merge(r, "feature");
    Result res = merge(r, "feature");
    assert(!res.ok && contains(res.message, "up to date"));
}

void merge_with_custom_message() {
    Repo r = repoWithFeature();
    commitFile(r, "a.txt", "x", "main 1");
    assert(merge(r, "feature", "Bring in feature").ok);
    assert(r.commits.at(r.branches.at("main")).message == "Bring in feature");
}

void merge_base_is_the_split_point() {
    Repo r = freshRepo();
    std::string base = commitFile(r, "a.txt", "1", "base");
    createBranch(r, "feature");
    commitFile(r, "a.txt", "2", "main");
    switchBranch(r, "feature");
    commitFile(r, "f.txt", "1", "feature");
    assert(mergeBase(r, r.branches.at("main"), r.branches.at("feature")) == base);
}

}  // namespace

int runMergeTests() {
    int passed = 0;
    std::cout << "Merge tests:\n";
    RUN(fast_forward_moves_label_without_new_commit);
    RUN(merge_commit_has_two_parents);
    RUN(merge_combines_files_from_both_sides);
    RUN(merge_takes_their_change_to_shared_file);
    RUN(conflict_is_an_error_and_changes_nothing);
    RUN(same_change_on_both_sides_is_fine);
    RUN(merge_errors);
    RUN(already_up_to_date);
    RUN(merge_with_custom_message);
    RUN(merge_base_is_the_split_point);
    return passed;
}

// --- rebase (Part 8) --------------------------------------------------
namespace {

// main: base, then "main 1". feature: from base, two commits of its own.
// Returns the repo with feature checked out.
Repo forkedRepo(std::string& f1, std::string& f2) {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "base", "base");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    f1 = commitFile(r, "f.txt", "one", "feature 1");
    f2 = commitFile(r, "f.txt", "two", "feature 2");
    switchBranch(r, "main");
    commitFile(r, "m.txt", "main work", "main 1");
    switchBranch(r, "feature");
    return r;
}

// Follows first parents from a branch tip, newest first.
std::vector<std::string> chain(const Repo& r, const std::string& branch) {
    std::vector<std::string> ids;
    for (std::string id = r.branches.at(branch); !id.empty();) {
        ids.push_back(id);
        const Commit& c = r.commits.at(id);
        assert(c.parents.size() <= 1);  // straight line: no merge commits
        id = c.parents.empty() ? "" : c.parents[0];
    }
    return ids;
}

void rebase_makes_a_straight_line() {
    std::string f1, f2;
    Repo r = forkedRepo(f1, f2);
    std::string mainTip = r.branches.at("main");
    assert(rebase(r, "main").ok);
    std::vector<std::string> ids = chain(r, "feature");
    assert(ids.size() == 4);              // feature 2, feature 1, main 1, base
    assert(ids[2] == mainTip);            // sits right on top of main
    assert(r.branches.at("main") == mainTip);  // main didn't move
}

void rebase_keeps_messages_with_new_ids() {
    std::string f1, f2;
    Repo r = forkedRepo(f1, f2);
    Result res = rebase(r, "main");
    std::vector<std::string> ids = chain(r, "feature");
    assert(r.commits.at(ids[0]).message == "feature 2");
    assert(r.commits.at(ids[1]).message == "feature 1");
    assert(ids[0] != f2 && ids[1] != f1);                 // new IDs
    assert(contains(res.message, f1 + " -> " + ids[1]));  // old -> new shown
    assert(contains(res.message, f2 + " -> " + ids[0]));
}

void rebase_result_has_both_sides_files() {
    std::string f1, f2;
    Repo r = forkedRepo(f1, f2);
    rebase(r, "main");
    assert(r.workdir.at("f.txt") == "two");
    assert(r.workdir.at("m.txt") == "main work");
    assert(r.commits.at(r.branches.at("feature")).files == r.workdir);
    // The first replayed commit has main's file but only feature's first change.
    const Commit& first = r.commits.at(chain(r, "feature")[1]);
    assert(first.files.at("f.txt") == "one");
    assert(first.files.at("m.txt") == "main work");
}

void rebase_conflict_changes_nothing() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "base", "base");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "x.txt", "ok", "feature 1");
    std::string tip = commitFile(r, "a.txt", "feature version", "feature 2");
    switchBranch(r, "main");
    commitFile(r, "a.txt", "main version", "main 1");
    switchBranch(r, "feature");
    size_t before = r.commits.size();
    Result res = rebase(r, "main");
    assert(!res.ok && contains(res.message, "a.txt"));
    assert(r.branches.at("feature") == tip);
    assert(r.commits.size() == before);  // the half-done copy was removed
    assert(r.workdir.at("a.txt") == "feature version");
}

void rebase_skips_changes_already_on_target() {
    Repo r = freshRepo();
    commitFile(r, "a.txt", "base", "base");
    createBranch(r, "feature");
    switchBranch(r, "feature");
    commitFile(r, "a.txt", "same fix", "fix on feature");
    commitFile(r, "f.txt", "new", "feature work");
    switchBranch(r, "main");
    commitFile(r, "a.txt", "same fix", "fix on main");
    switchBranch(r, "feature");
    Result res = rebase(r, "main");
    assert(res.ok && contains(res.message, "skipped"));
    assert(chain(r, "feature").size() == 3);  // base, fix on main, feature work
}

void rebase_up_to_date_and_fast_forward() {
    std::string f1, f2;
    Repo r = forkedRepo(f1, f2);
    rebase(r, "main");
    assert(contains(rebase(r, "main").message, "up to date"));
    switchBranch(r, "main");
    Result res = rebase(r, "feature");  // main has nothing of its own
    assert(res.ok && contains(res.message, "fast-forward"));
    assert(r.branches.at("main") == r.branches.at("feature"));
}

void rebase_errors() {
    std::string f1, f2;
    Repo r = forkedRepo(f1, f2);
    assert(!rebase(r, "feature").ok);  // onto itself
    assert(!rebase(r, "nope").ok);
    writeFile(r, "f.txt", "unsaved");
    assert(contains(rebase(r, "main").message, "uncommitted"));
}

}  // namespace

int runRebaseTests() {
    int passed = 0;
    std::cout << "Rebase tests:\n";
    RUN(rebase_makes_a_straight_line);
    RUN(rebase_keeps_messages_with_new_ids);
    RUN(rebase_result_has_both_sides_files);
    RUN(rebase_conflict_changes_nothing);
    RUN(rebase_skips_changes_already_on_target);
    RUN(rebase_up_to_date_and_fast_forward);
    RUN(rebase_errors);
    return passed;
}
