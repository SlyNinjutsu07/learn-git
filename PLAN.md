# Git Quest — a terminal game for learning git

## 1. Concept
A text-adventure-style game in the terminal. Each level gives the player a goal ("Create a repo and make your first commit"), the player types real git-style commands (`git init`, `git add hello.txt`, `git commit -m "first"`), and the game redraws an ASCII picture of the repo after every command: working directory, staging area, commit graph, branches, HEAD, and a fake "remote".

**Key decision: the game simulates git, it does not run real git.** A small in-memory model (commits, branches, HEAD, a remote) is far easier to control, draw, reset and check for "level complete" than shelling out to real git. The commands mimic real syntax so the skills transfer.

## 2. Language: C++17
C++ is the easier read for this project: `std::string`, `std::vector`, `std::map` and classes remove the manual memory/string handling C would need. Use a small, plain subset (structs, vectors, maps, free functions) — no templates or inheritance trickery.

## 3. Features by level
| # | Level | Commands taught | Visual focus |
|---|-------|-----------------|--------------|
| 1 | Init | `git init`, `git status` | empty repo appears |
| 2 | First commit | `touch`/`edit <file>`, `git add`, `git commit -m` | working dir → stage → commit |
| 3 | History | `git log`, more commits | commit chain grows |
| 4 | Branches | `git branch`, `git switch`/`checkout` | branch labels + HEAD arrow |
| 5 | Merge | `git merge` (fast-forward, then 3-way) | merge commit with two parents |
| 6 | Remote | `git remote add`, `git push`, `git clone` | local vs `origin` side by side |
| 7 | Pull | `git fetch`, `git pull` (teammate commits appear on remote) | `origin/main` vs `main` |
| 8 | Rebase | `git rebase main` | commits replayed with new IDs |
| 9 (stretch) | Conflicts | merge with same-file edits, resolve, commit | conflict markers |

Built-in helpers: `help`, `hint`, `goal`, `reset` (restart level), `quit`.

## 4. Example screen
```
 Level 5: Merge the feature branch into main
 ────────────────────────────────────────────
  Working dir: hello.txt  readme.txt
  Staged:      (nothing)

        a1f3 ── b72c ── e9d0   (main) <- HEAD
                  \
                   c4e1 ── f02a   (feature)

  origin: (no remote)
 ────────────────────────────────────────────
 > git merge feature
```
Use ANSI colors: green = staged, red = modified, yellow = branch names, cyan = HEAD.

## 5. Architecture (model / commands / render / levels kept separate)
```
learn-git/
├── PLAN.md
├── README.MD
├── AGENTS.MD            # conventions for AI helpers (see §8)
├── Makefile             # or CMakeLists.txt
├── src/
│   ├── main.cpp         # entry point, starts the game
│   ├── repo.hpp/.cpp    # Commit, Repo: files, stage, commits, branches, HEAD
│   ├── remote.hpp/.cpp  # push/fetch/pull between two Repo objects
│   ├── commands.hpp/.cpp# parse input line → call repo functions, return message
│   ├── render.hpp/.cpp  # draw status + ASCII commit graph with colors
│   ├── levels.hpp/.cpp  # level text, setup, and "is goal met?" checks
│   └── game.hpp/.cpp    # main loop: render → read → run → check goal
└── tests/
    └── test_repo.cpp    # plain asserts for commit/merge/rebase logic
```
**Core data model (simplified):**
```cpp
struct Commit {
    std::string id;                          // short fake hash, e.g. "a1f3"
    std::string message;
    std::vector<std::string> parents;        // 0, 1, or 2 (merge)
    std::map<std::string, std::string> files;// snapshot: filename → content
};
struct Repo {
    bool initialized = false;
    std::map<std::string, std::string> workdir, staged;
    std::map<std::string, Commit> commits;
    std::map<std::string, std::string> branches; // name → commit id
    std::string head = "main";                   // current branch
};
```
- **Merge**: if target is ancestor → fast-forward; else create commit with 2 parents (combine file maps; conflict only if same file differs on both sides — stretch goal).
- **Rebase**: find common ancestor, replay each commit after it onto the new base, giving each a new id; move branch pointer.
- **Remote**: a second `Repo` called `origin`; push copies missing commits + updates branch; fetch does the reverse into `origin/main`; pull = fetch + merge.

## 6. Size & difficulty estimate
- **Files:** ~14 (7 `.cpp`, 6 `.hpp`, 1 test) + Makefile + docs ≈ **17 files total**.
- **Code:** roughly **1,500–2,500 lines** of C++.
- **Difficulty:** beginner-to-intermediate. Levels 1–4 are easy (maps and strings). The hard parts are, in order: (1) drawing the branching commit graph nicely, (2) rebase, (3) 3-way merge/conflicts. Expect a working MVP (levels 1–4) in a weekend; full game in 2–4 weeks part-time.

## 7. Build milestones (each one playable + committed)
1. Makefile + `main.cpp` that reads commands in a loop and echoes them.
2. `repo` model: init, add, commit, log, status — with unit tests.
3. `render`: linear commit chain + status panel.
4. `levels` + `game`: levels 1–3 with goal checks → **MVP**.
5. Branches + switch + graph drawing with forks (level 4).
6. Merge (fast-forward then 3-way) (level 5).
7. Remote, push, fetch, pull (levels 6–7).
8. Rebase (level 8).
9. Polish: colors, hints, level select, conflicts (stretch).

## 8. Rules of thumb for vibecoding this
1. **One small slice at a time.** Ask the AI for one milestone, compile, play it, then move on. Never "write the whole game".
2. **Use git on your git game.** Commit after every working step — it's free practice and your undo button when the AI breaks things.
3. **Read every diff.** If you can't explain a function, ask the AI to explain or simplify it before accepting.
4. **Keep the model pure.** `repo.cpp` never prints; `render.cpp` never changes state. This keeps AI-generated code from turning into spaghetti.
5. **Test the logic, eyeball the visuals.** Write asserts for merge/rebase results; check the drawing by playing.
6. **Compile strict:** `-std=c++17 -Wall -Wextra -g`, and fix warnings immediately.
7. **Fill in AGENTS.MD** with the rules above (C++17 subset, file layout, no real git calls, no printing from model) so every AI session follows them.
8. **Cut scope early.** Conflicts, `git stash`, `reset --hard` etc. are stretch goals — ship levels 1–8 first.
9. **When stuck on a bug, give the AI the exact input, expected output, and actual output**, not "it's broken".

