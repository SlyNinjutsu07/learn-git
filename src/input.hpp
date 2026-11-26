// Git Quest - keyboard input with line editing.
//
// A plain std::getline can't handle arrow keys: the terminal sends them
// as escape codes (Left = ESC [ D) and just echoes them as "^[[D". This
// module puts the terminal in "raw" mode while reading a line, so we
// get every key press and can handle it ourselves:
//   Left/Right, Home/End, Ctrl-A/Ctrl-E   move the cursor
//   Backspace, Delete                       remove a character
//   Up/Down                                 walk through past commands
//   Ctrl-D on an empty line, or Ctrl-C      quit
//
// The key decoding and editing logic is kept separate from the terminal
// code so it can be unit-tested without a real keyboard.

#pragma once

#include <string>
#include <vector>

enum class KeyType {
    Char,       // a printable character (text holds its bytes)
    Enter,
    Backspace,
    Delete,
    Left,
    Right,
    Up,
    Down,
    Home,
    End,
    CtrlC,
    CtrlD,
    Ignored,    // anything we don't use (F-keys, lone Esc, ...)
};

struct Key {
    KeyType type;
    std::string text;  // only used for KeyType::Char
};

// Turns raw bytes from the terminal into key presses.
std::vector<Key> decodeKeys(const std::string& bytes);

// The line being typed, plus command history for Up/Down.
struct LineEditor {
    std::string buffer;                // what's typed so far
    size_t cursor = 0;                 // byte position in buffer
    std::vector<std::string> history;  // past commands, oldest first
    size_t historyPos = 0;             // == history.size() when not browsing
    std::string draft;                 // the unfinished line saved while browsing
};

enum class EditResult { Continue, Submit, Quit };

// Applies one key press to the editor.
EditResult applyKey(LineEditor& ed, const Key& key);

// Starts a fresh line (keeps history).
void resetLine(LineEditor& ed);

// Shows `prompt` and reads one line into `out`. Returns false when the
// player quits (Ctrl-D / Ctrl-C / end of input). Falls back to plain
// getline when input isn't a terminal (e.g. piped in for testing).
bool readLine(const std::string& prompt, LineEditor& ed, std::string& out);
