// Git Quest - keyboard input. See input.hpp for the overview.

#include "input.hpp"

#include <algorithm>
#include <iostream>

#include <poll.h>
#include <termios.h>
#include <unistd.h>

namespace {

// --- UTF-8 helpers -----------------------------------------------------
// Letters like "é" take 2+ bytes. Continuation bytes look like 10xxxxxx;
// skipping them keeps the cursor on whole characters.
bool isContinuation(unsigned char b) { return (b & 0xC0) == 0x80; }

size_t prevCharStart(const std::string& s, size_t pos) {
    if (pos == 0) return 0;
    pos--;
    while (pos > 0 && isContinuation(s[pos])) pos--;
    return pos;
}

size_t nextCharEnd(const std::string& s, size_t pos) {
    if (pos >= s.size()) return s.size();
    pos++;
    while (pos < s.size() && isContinuation(s[pos])) pos++;
    return pos;
}

// How many columns the text takes on screen (one per character).
size_t displayWidth(const std::string& s) {
    size_t width = 0;
    for (unsigned char b : s) {
        width += !isContinuation(b);
    }
    return width;
}

// Number of bytes in a UTF-8 character, from its first byte.
size_t utf8Length(unsigned char first) {
    if (first >= 0xF0) return 4;
    if (first >= 0xE0) return 3;
    if (first >= 0xC0) return 2;
    return 1;
}

// Escape sequences look like ESC [ ... <final letter> or ESC O <letter>.
// Returns the key and how many bytes it used.
Key decodeEscape(const std::string& b, size_t i, size_t& used) {
    used = 1;
    if (i + 1 >= b.size() || (b[i + 1] != '[' && b[i + 1] != 'O')) {
        return {KeyType::Ignored, ""};  // a lone Esc press
    }
    size_t j = i + 2;
    std::string params;
    while (j < b.size() && !(b[j] >= 0x40 && b[j] <= 0x7E)) {
        params += b[j++];
    }
    if (j >= b.size()) {
        used = b.size() - i;  // cut-off sequence: drop it
        return {KeyType::Ignored, ""};
    }
    used = j - i + 1;
    switch (b[j]) {
        case 'A': return {KeyType::Up, ""};
        case 'B': return {KeyType::Down, ""};
        case 'C': return {KeyType::Right, ""};
        case 'D': return {KeyType::Left, ""};
        case 'H': return {KeyType::Home, ""};
        case 'F': return {KeyType::End, ""};
        case '~':
            if (params == "1" || params == "7") return {KeyType::Home, ""};
            if (params == "4" || params == "8") return {KeyType::End, ""};
            if (params == "3") return {KeyType::Delete, ""};
            break;
    }
    return {KeyType::Ignored, ""};
}

// --- Terminal raw mode ---------------------------------------------------
// While this object exists the terminal sends us every key right away and
// doesn't echo anything. Its destructor always restores the old settings.
class RawMode {
public:
    RawMode() {
        tcgetattr(STDIN_FILENO, &saved_);
        termios raw = saved_;
        raw.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);  // no line buffering/echo/signals
        raw.c_iflag &= ~(IXON | ICRNL);                    // no Ctrl-S/Q, keep Enter as \r
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSADRAIN, &raw);
    }
    ~RawMode() { tcsetattr(STDIN_FILENO, TCSADRAIN, &saved_); }
    RawMode(const RawMode&) = delete;
    RawMode& operator=(const RawMode&) = delete;

private:
    termios saved_;
};

// Waits for one key, then grabs any bytes that arrived with it (the rest
// of an escape sequence, or pasted text). Returns "" on end of input.
std::string readChunk() {
    char buf[256];
    ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
    if (n <= 0) return "";
    std::string chunk(buf, n);
    pollfd pfd = {STDIN_FILENO, POLLIN, 0};
    while (poll(&pfd, 1, 20) > 0) {  // escape codes arrive within a few ms
        n = read(STDIN_FILENO, buf, sizeof buf);
        if (n <= 0) break;
        chunk.append(buf, n);
    }
    return chunk;
}

// Redraws the prompt and buffer, then puts the cursor in the right spot.
void redraw(const std::string& prompt, const LineEditor& ed) {
    std::string out = "\r" + prompt + ed.buffer + "\033[K";  // \033[K clears to end of line
    size_t after = displayWidth(ed.buffer.substr(ed.cursor));
    if (after > 0) {
        out += "\033[" + std::to_string(after) + "D";  // move left
    }
    std::cout << out << std::flush;
}

void showHistoryEntry(LineEditor& ed) {
    ed.buffer = ed.historyPos < ed.history.size() ? ed.history[ed.historyPos] : ed.draft;
    ed.cursor = ed.buffer.size();
}

}  // namespace

std::vector<Key> decodeKeys(const std::string& b) {
    std::vector<Key> keys;
    size_t i = 0;
    while (i < b.size()) {
        unsigned char c = b[i];
        size_t used = 1;
        if (c == 27) {
            keys.push_back(decodeEscape(b, i, used));
        } else if (c == '\r' || c == '\n') {
            keys.push_back({KeyType::Enter, ""});
            // Treat \r\n as a single Enter.
            if (c == '\r' && i + 1 < b.size() && b[i + 1] == '\n') used = 2;
        } else if (c == 127 || c == 8) {
            keys.push_back({KeyType::Backspace, ""});
        } else if (c == 1) {
            keys.push_back({KeyType::Home, ""});   // Ctrl-A
        } else if (c == 5) {
            keys.push_back({KeyType::End, ""});    // Ctrl-E
        } else if (c == 3) {
            keys.push_back({KeyType::CtrlC, ""});
        } else if (c == 4) {
            keys.push_back({KeyType::CtrlD, ""});
        } else if (c == '\t') {
            keys.push_back({KeyType::Char, " "});  // no tab completion; type a space
        } else if (c < 32) {
            keys.push_back({KeyType::Ignored, ""});
        } else {
            used = std::min(utf8Length(c), b.size() - i);
            keys.push_back({KeyType::Char, b.substr(i, used)});
        }
        i += used;
    }
    return keys;
}

void resetLine(LineEditor& ed) {
    ed.buffer.clear();
    ed.cursor = 0;
    ed.draft.clear();
    ed.historyPos = ed.history.size();
}

EditResult applyKey(LineEditor& ed, const Key& key) {
    switch (key.type) {
        case KeyType::Char:
            ed.buffer.insert(ed.cursor, key.text);
            ed.cursor += key.text.size();
            break;
        case KeyType::Backspace:
            if (ed.cursor > 0) {
                size_t start = prevCharStart(ed.buffer, ed.cursor);
                ed.buffer.erase(start, ed.cursor - start);
                ed.cursor = start;
            }
            break;
        case KeyType::Delete:
            ed.buffer.erase(ed.cursor, nextCharEnd(ed.buffer, ed.cursor) - ed.cursor);
            break;
        case KeyType::Left:  ed.cursor = prevCharStart(ed.buffer, ed.cursor); break;
        case KeyType::Right: ed.cursor = nextCharEnd(ed.buffer, ed.cursor); break;
        case KeyType::Home:  ed.cursor = 0; break;
        case KeyType::End:   ed.cursor = ed.buffer.size(); break;
        case KeyType::Up:
            if (ed.historyPos > 0) {
                if (ed.historyPos == ed.history.size()) ed.draft = ed.buffer;
                ed.historyPos--;
                showHistoryEntry(ed);
            }
            break;
        case KeyType::Down:
            if (ed.historyPos < ed.history.size()) {
                ed.historyPos++;
                showHistoryEntry(ed);
            }
            break;
        case KeyType::Enter:
            // Remember the command (skip blanks and back-to-back repeats).
            if (!ed.buffer.empty() && (ed.history.empty() || ed.history.back() != ed.buffer)) {
                ed.history.push_back(ed.buffer);
            }
            return EditResult::Submit;
        case KeyType::CtrlC:
            return EditResult::Quit;
        case KeyType::CtrlD:
            // Like a shell: quit on an empty line, otherwise delete forward.
            if (ed.buffer.empty()) return EditResult::Quit;
            ed.buffer.erase(ed.cursor, nextCharEnd(ed.buffer, ed.cursor) - ed.cursor);
            break;
        case KeyType::Ignored:
            break;
    }
    return EditResult::Continue;
}

bool readLine(const std::string& prompt, LineEditor& ed, std::string& out) {
    if (!isatty(STDIN_FILENO)) {
        std::cout << prompt << std::flush;
        return static_cast<bool>(std::getline(std::cin, out));
    }

    resetLine(ed);
    RawMode raw;
    redraw(prompt, ed);
    while (true) {
        std::string chunk = readChunk();
        if (chunk.empty()) {
            std::cout << "\r\n";
            return false;
        }
        for (const Key& key : decodeKeys(chunk)) {
            EditResult r = applyKey(ed, key);
            if (r == EditResult::Submit) {
                out = ed.buffer;
                std::cout << "\r\n" << std::flush;
                return true;
            }
            if (r == EditResult::Quit) {
                std::cout << "\r\n" << std::flush;
                return false;
            }
        }
        redraw(prompt, ed);
    }
}
