// Git Quest - tests for remotes: remote add, push, fetch, pull, clone.

#include "commands.hpp"
#include "graph.hpp"
#include "remote.hpp"
#include "render.hpp"
#include "test_util.hpp"

namespace {

const std::string kUrl = "https://example.com/test/repo.git";

// Write, stage and commit one file. Returns the new commit id.
std::string commitFile(Repo& r, const std::string& file, const std::string& content,
                       const std::string& msg) {
    writeFile(r, file, content);
    assert(add(r, file).ok);
    assert(commit(r, msg).ok);
    return headCommitId(r);
}

// A repo with 2 commits, connected to an empty server.
Repo connectedRepo() {
    Repo r;
    r.server.exists = true;
    r.server.url = kUrl;
    init(r);
    commitFile(r, "a.txt", "1", "one");
    commitFile(r, "a.txt", "2", "two");
    assert(remoteAdd(r, "origin", kUrl).ok);
    return r;
}

// Someone else's repo: clones the same server, commits, pushes.
void otherPersonPushes(Repo& r, const std::string& file, const std::string& msg) {
    Repo other;
    other.server = r.server;
    assert(clone(other, kUrl).ok);
    commitFile(other, file, "theirs", msg);
    assert(push(other, "main").ok);
    r.server = other.server;  // the server is shared in real life
}

void remote_add_checks_name_and_url() {
    Repo r;
    r.server.exists = true;
    r.server.url = kUrl;
    assert(!remoteAdd(r, "origin", kUrl).ok);  // needs git init
    init(r);
    assert(!remoteAdd(r, "upstream", kUrl).ok);
    assert(!remoteAdd(r, "origin", "https://wrong").ok);
    assert(remoteAdd(r, "origin", kUrl).ok);
    assert(!remoteAdd(r, "origin", kUrl).ok);  // already set
    assert(contains(remoteList(r, true).message, kUrl));
}

void push_needs_a_remote() {
    Repo r;
    init(r);
    commitFile(r, "a.txt", "1", "one");
    assert(contains(push(r, "").message, "git remote add"));
}

void push_copies_commits_and_moves_server_branch() {
    Repo r = connectedRepo();
    Result res = push(r, "");
    assert(res.ok && contains(res.message, "2 commits uploaded"));
    assert(r.server.commits.size() == 2);
    assert(r.server.branches.at("main") == r.branches.at("main"));
    assert(r.remoteBranches.at("main") == r.branches.at("main"));  // origin/main
}

void second_push_sends_only_new_commits() {
    Repo r = connectedRepo();
    push(r, "");
    commitFile(r, "a.txt", "3", "three");
    assert(contains(push(r, "").message, "1 commit uploaded"));
    assert(contains(push(r, "").message, "up to date"));
}

void push_rejected_when_server_is_ahead() {
    Repo r = connectedRepo();
    push(r, "");
    otherPersonPushes(r, "b.txt", "their work");
    std::string serverTip = r.server.branches.at("main");
    commitFile(r, "a.txt", "3", "my work");
    Result res = push(r, "");
    assert(!res.ok && contains(res.message, "git pull"));
    assert(r.server.branches.at("main") == serverTip);  // server unchanged
}

void fetch_moves_origin_main_but_not_main() {
    Repo r = connectedRepo();
    push(r, "");
    std::string myMain = r.branches.at("main");
    otherPersonPushes(r, "b.txt", "their work");
    std::string serverTip = r.server.branches.at("main");
    assert(r.remoteBranches.at("main") == myMain);  // stale until we fetch
    Result res = fetch(r);
    assert(res.ok && contains(res.message, "1 new commit"));
    assert(r.remoteBranches.at("main") == serverTip);
    assert(r.branches.at("main") == myMain);         // our branch didn't move
    assert(r.workdir.count("b.txt") == 0);           // nor our files
    assert(r.commits.count(serverTip) == 1);         // but we have the commit
    assert(contains(fetch(r).message, "nothing new"));
}

void pull_fast_forwards_when_only_they_changed() {
    Repo r = connectedRepo();
    push(r, "");
    otherPersonPushes(r, "b.txt", "their work");
    Result res = pull(r);
    assert(res.ok && contains(res.message, "Fast-forward"));
    assert(r.branches.at("main") == r.server.branches.at("main"));
    assert(r.workdir.at("b.txt") == "theirs");
}

void pull_merges_when_both_changed() {
    Repo r = connectedRepo();
    push(r, "");
    otherPersonPushes(r, "b.txt", "their work");
    commitFile(r, "c.txt", "mine", "my work");
    Result res = pull(r);
    assert(res.ok && contains(res.message, "TWO parents"));
    const Commit& m = r.commits.at(r.branches.at("main"));
    assert(m.parents.size() == 2);
    assert(m.message == "Merge remote-tracking branch 'origin/main'");
    assert(push(r, "").ok);  // now the push goes through
    assert(r.server.branches.at("main") == r.branches.at("main"));
}

void pull_when_nothing_new() {
    Repo r = connectedRepo();
    push(r, "");
    Result res = pull(r);
    assert(res.ok && contains(res.message, "Already up to date"));
}

void clone_copies_everything() {
    Repo source = connectedRepo();
    push(source, "");
    Repo r;
    r.server = source.server;
    Result res = clone(r, kUrl);
    assert(res.ok);
    assert(r.initialized && r.originUrl == kUrl);
    assert(r.branches.at("main") == source.branches.at("main"));
    assert(r.remoteBranches.at("main") == source.branches.at("main"));
    assert(r.workdir.at("a.txt") == "2");
    assert(r.commits.size() == 2);
}

void clone_errors() {
    Repo r;
    assert(!clone(r, kUrl).ok);  // no server in this level
    r.server.exists = true;
    r.server.url = kUrl;
    assert(!clone(r, "https://wrong").ok);
    init(r);
    assert(!clone(r, kUrl).ok);  // folder is already a repo
}

void typed_remote_commands() {
    Repo r;
    r.server.exists = true;
    r.server.url = kUrl;
    runCommand(r, "git init");
    commitFile(r, "a.txt", "1", "one");
    assert(runCommand(r, "git remote add origin " + kUrl).ok);
    assert(runCommand(r, "git remote").message == "origin");
    assert(runCommand(r, "git push -u origin main").ok);
    assert(runCommand(r, "git push origin").ok);
    assert(runCommand(r, "git fetch origin").ok);
    assert(runCommand(r, "git pull origin main").ok);
    assert(!runCommand(r, "git push upstream main").ok);
    assert(!runCommand(r, "git clone").ok);
}

void drawing_shows_origin_and_server() {
    Repo r = connectedRepo();
    push(r, "");
    otherPersonPushes(r, "b.txt", "their work");
    commitFile(r, "c.txt", "mine", "my work");
    fetch(r);
    // main and origin/main have each got a commit the other hasn't: 2 rows.
    std::vector<std::string> g = drawGraph(r, false);
    assert(g.size() == 3);
    assert(contains(g[0], "(HEAD -> main)"));
    assert(contains(g[2], "(origin/main)"));
    RenderOptions plain;
    plain.color = false;
    std::string screen = renderScreen(r, "t", "", plain);
    assert(contains(screen, "Server:      " + kUrl + "  (your origin)"));
    assert(contains(screen, "On server:   main at " + r.server.branches.at("main")));
}

void merged_commits_stay_drawn_without_a_label() {
    Repo r = connectedRepo();
    push(r, "");
    otherPersonPushes(r, "b.txt", "their work");
    std::string theirs = r.server.branches.at("main");
    commitFile(r, "c.txt", "mine", "my work");
    pull(r);
    push(r, "");  // main and origin/main now both point at the merge commit
    std::vector<std::string> g = drawGraph(r, false);
    assert(g.size() == 3);                // still two rows, not one
    assert(contains(g[0], "(HEAD -> main, origin/main)"));
    assert(contains(g[1], "┌") && contains(g[1], "┘"));  // merge line
    assert(contains(g[2], theirs));       // the teammate's commit is shown
}

void no_server_panel_in_levels_without_one() {
    Repo r;
    RenderOptions plain;
    plain.color = false;
    assert(!contains(renderScreen(r, "t", "", plain), "Server:"));
}

}  // namespace

int runRemoteTests() {
    int passed = 0;
    std::cout << "Remote tests:\n";
    RUN(remote_add_checks_name_and_url);
    RUN(push_needs_a_remote);
    RUN(push_copies_commits_and_moves_server_branch);
    RUN(second_push_sends_only_new_commits);
    RUN(push_rejected_when_server_is_ahead);
    RUN(fetch_moves_origin_main_but_not_main);
    RUN(pull_fast_forwards_when_only_they_changed);
    RUN(pull_merges_when_both_changed);
    RUN(pull_when_nothing_new);
    RUN(clone_copies_everything);
    RUN(clone_errors);
    RUN(typed_remote_commands);
    RUN(drawing_shows_origin_and_server);
    RUN(merged_commits_stay_drawn_without_a_label);
    RUN(no_server_panel_in_levels_without_one);
    return passed;
}
