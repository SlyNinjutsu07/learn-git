# AGENTS.MD — Git Quest build instructions

You are building **Git Quest**, a C++17 terminal game that teaches git. The full design is in `PLAN.md`; read it before writing any code. This file says **how** to build it: one part at a time, and the human tests each part before you start the next.

---

## The golden rule: one part, then stop

The project has **8 parts** (listed below). For each part:

1. **Check progress.** Find the first unchecked part in the Progress tracker. Work on that part only.
2. **Build it.** Write only the code that part needs. Don't start later parts, even if it looks easy.
3. **Check it yourself.** Run `make` with no warnings, then `make test`, and fix anything that fails.
4. **Hand it back** using the handoff template below, then **stop and wait**.
5. **Wait for the human.** Only start the next part after they say it works ("next", "ready", "looks good", etc.).
   - If they report a bug, fix it inside the current part, hand it back again, and wait again.
   - When they approve, tick the box in the Progress tracker and suggest a commit message, e.g. `git commit -am "Part 2: repo model"`. Don't commit unless they ask.

Never do two parts in one turn. Never tick a box before the human approves.

---

## Progress tracker

- [x] Part 1: Skeleton and command loop
- [x] Part 2: Repo model (init, add, commit, log, status)
- [x] Part 3: Renderer (status panel and straight-line commit history)
- [x] Part 4: Levels and game loop, levels 1–3 (**first playable version**)
- [x] Part 5: Branches and switching (level 4)
- [ ] Part 6: Merge (level 5)
- [ ] Part 7: Remote: push, fetch, pull (levels 6–7)
- [ ] Part 8: Rebase (level 8)
- [ ] *(Optional extra, only if the human asks)* Polish: conflicts, level select, more hints

---

## The parts

### Part 1: Skeleton and command loop
- **Build:** `Makefile` (targets `all`, `run`, `test`, `clean`), plus `src/main.cpp` with a loop that shows a `> ` prompt, reads a line, echoes it back, and exits on `quit`. Add an empty `tests/test_repo.cpp` that prints `all tests passed`.
- **Done when:** `make && ./gitquest` echoes input, `quit` exits, and `make test` passes.
- **How the human tests it:** run `make run`, type a few lines, then type `quit`.

### Part 2: Repo model
- **Build:** `src/repo.hpp/.cpp` with the `Commit` and `Repo` structs from PLAN.md §5, plus functions `init`, `writeFile` (fake file edit), `add`, `commit`, `log`, `status`. Short fake IDs (4 hex characters). Committing with nothing staged gives an error message. This code returns strings and never prints.
- **Tests:** add `assert`-based tests in `tests/test_repo.cpp` for init, add, commit, the parent links, and the empty-commit error.
- **Done when:** `make test` passes.
- **How the human tests it:** run `make test`, and read the test names so they know what's covered.

### Part 3: Renderer
- **Build:** `src/render.hpp/.cpp`. Draws the level header, the working dir and staged files, and a straight-line history (`a1f3 ── b72c (main) <- HEAD`). Uses ANSI colors (green = staged, red = modified, yellow = branch, cyan = HEAD). Connect it to `commands.hpp/.cpp` so typing `git init`, `edit <file>`, `git add`, `git commit -m "..."`, `git log` and `git status` works and the screen redraws after each command.
- **Done when:** the human can make 3 commits and watch the history grow.
- **How the human tests it:** run `make run`, type `git init`, `edit hello.txt`, `git add hello.txt`, `git commit -m "first"`, and repeat twice more.

### Part 4: Levels and game loop (first playable version)
- **Build:** `src/levels.hpp/.cpp` and `src/game.hpp/.cpp`. A level has a title, a goal, a hint, a setup function and a goal-check function. Add the `help`, `hint`, `goal`, `reset` and `quit` commands. Write levels 1–3 from PLAN.md §3. Show "Level complete!" and move to the next level.
- **Done when:** levels 1–3 can be beaten from start to finish.
- **How the human tests it:** play levels 1–3, try `hint` and `reset`, and try a wrong command to check the error message is friendly.

### Part 5: Branches
- **Build:** `git branch <name>`, `git branch` (list), `git switch <name>` and `git checkout <name>`. Switching branches loads that branch's files into the working dir. Teach the renderer to draw a fork (two lines from one commit). Add level 4.
- **Tests:** branch creation, switching, and committing on a branch moves only that branch.
- **How the human tests it:** play level 4, make commits on two branches, and check the drawing forks correctly.

### Part 6: Merge
- **Build:** `git merge <branch>`. If the current branch is behind, just move it forward (fast-forward). Otherwise create a merge commit with 2 parents. If both sides changed the same file differently, give a simple error for now (full conflicts are the optional extra). Draw the merge commit. Add level 5.
- **Tests:** a fast-forward merge, a merge commit with 2 parents, and a merge that combines files.
- **How the human tests it:** play level 5, and try both a fast-forward merge and a real merge.

### Part 7: Remote
- **Build:** `src/remote.hpp/.cpp`. `origin` is a second `Repo`. Add `git remote add origin`, `git push`, `git fetch`, `git pull` and `git clone`. Show `origin/main` in the drawing next to the local history. Level 7 fakes a teammate pushing commits to `origin` so the player has to pull. Add levels 6–7.
- **Tests:** push copies commits, fetch updates `origin/main` without moving `main`, and pull = fetch + merge.
- **How the human tests it:** play levels 6–7, and check that local and origin match after push and after pull.

### Part 8: Rebase
- **Build:** `git rebase <branch>`. Find the commit both branches share, then copy each later commit on top of the target branch with a **new ID**, and move the branch label. Show the old and new IDs so the player sees that rebase rewrites commits. Add level 8 and a "You beat Git Quest!" ending.
- **Tests:** after a rebase the history is a straight line, the commit messages are kept, and the IDs are new.
- **How the human tests it:** play level 8 and compare the drawing before and after the rebase.

---

## Handoff template (use this every time you stop)

```
## Part N done: <name>

What I built:
- <short bullets: files added/changed and what each does>

How to test it:
1. <exact command, e.g. make run>
2. <exact things to type>
3. Expected: <what they should see>

Automated checks: make ✅ (0 warnings), make test ✅ (<X> tests)

Known limits / not done yet:
- <anything left for later parts>

Reply "next" when you're ready for Part N+1, or tell me what's broken.
```

---

## Code rules

- **C++17, plain subset:** structs, `std::string`, `std::vector`, `std::map` and free functions. No inheritance, no templates you write yourself, no outside libraries.
- **Compile flags:** `-std=c++17 -Wall -Wextra -g`. Fix every warning.
- **Never run real git** from the game. Everything is faked in memory.
- **Keep the parts separate:**
  - `repo.cpp` and `remote.cpp` handle the logic and never print anything.
  - `render.cpp` only draws and never changes anything.
  - `commands.cpp` turns a typed line into calls to those functions and returns a message.
  - `game.cpp` owns the main loop.
- **Small functions** (aim for under ~40 lines) with short comments that explain the *why*, written for a student.
- **Error messages teach.** For example: "Nothing staged. Use `git add <file>` first."
- **Ask before changing PLAN.md** or the file layout.
