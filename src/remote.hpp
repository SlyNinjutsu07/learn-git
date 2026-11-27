// Git Quest - remotes: talking to the server (Part 7).
//
// The server (repo.server) holds commits and branches. Your repo keeps
// "remote-tracking branches" like origin/main: where it last SAW each
// server branch. They only update when you talk to the server (fetch,
// pull, push, clone), so origin/main can be out of date - just like
// real git.

#pragma once

#include <string>

#include "repo.hpp"

// `git remote add origin <url>`: tells your repo where the server is.
Result remoteAdd(Repo& repo, const std::string& name, const std::string& url);

// `git remote` / `git remote -v`: lists the remotes.
Result remoteList(const Repo& repo, bool verbose);

// `git push`: uploads `branch` (current branch if empty) to the server.
// Refused if the server has commits you don't have yet.
Result push(Repo& repo, const std::string& branch);

// `git fetch`: downloads new commits and updates origin/* labels.
// Never touches your own branches or files.
Result fetch(Repo& repo);

// `git pull`: fetch, then merge origin/<current branch> into it.
Result pull(Repo& repo);

// `git clone <url>`: copies the server's repo into this empty folder.
Result clone(Repo& repo, const std::string& url);
