// Git Quest - tests for keyboard decoding and line editing.
// These feed in the exact bytes a terminal sends, no keyboard needed.

#include "input.hpp"
#include "test_util.hpp"

namespace {

// Types a byte string into an editor and returns the last result.
EditResult type(LineEditor& ed, const std::string& bytes) {
    EditResult r = EditResult::Continue;
    for (const Key& k : decodeKeys(bytes)) {
        r = applyKey(ed, k);
        if (r != EditResult::Continue) break;
    }
    return r;
}

const std::string kLeft = "\033[D", kRight = "\033[C";
const std::string kUp = "\033[A", kDown = "\033[B";

void arrow_keys_decode_to_keys_not_text() {
    auto keys = decodeKeys(kUp + kDown + kRight + kLeft);
    assert(keys.size() == 4);
    assert(keys[0].type == KeyType::Up);
    assert(keys[1].type == KeyType::Down);
    assert(keys[2].type == KeyType::Right);
    assert(keys[3].type == KeyType::Left);
}

void arrows_never_end_up_in_the_line() {
    LineEditor ed;
    // arrows, then F1, F5, Ctrl+Right: none of these should add text
    type(ed, "git" + kLeft + kRight + kUp + kDown + "\033OP\033[15~\033[1;5C");
    assert(ed.buffer == "git");  // no ^[[D junk
}

void left_arrow_then_type_inserts_in_middle() {
    LineEditor ed;
    type(ed, "gt" + kLeft + "i");
    assert(ed.buffer == "git");
}

void backspace_and_delete() {
    LineEditor ed;
    type(ed, "gitt\x7f");  // Backspace
    assert(ed.buffer == "git");
    type(ed, kLeft + kLeft + kLeft + "\033[3~");  // Delete at start
    assert(ed.buffer == "it");
}

void home_and_end_keys() {
    LineEditor ed;
    type(ed, "it\033[H" "g" "\033[F" "!");
    assert(ed.buffer == "git!");
    LineEditor ctrl;
    type(ctrl, "b\x01" "a" "\x05" "c");  // Ctrl-A, Ctrl-E
    assert(ctrl.buffer == "abc");
}

void up_and_down_browse_history() {
    LineEditor ed;
    assert(type(ed, "git init\r") == EditResult::Submit);
    resetLine(ed);
    type(ed, "git status\r");
    resetLine(ed);
    type(ed, "half typed");
    type(ed, kUp);
    assert(ed.buffer == "git status");
    type(ed, kUp);
    assert(ed.buffer == "git init");
    type(ed, kUp);  // stays at the oldest
    assert(ed.buffer == "git init");
    type(ed, kDown + kDown);
    assert(ed.buffer == "half typed");  // unfinished line comes back
}

void history_skips_blanks_and_repeats() {
    LineEditor ed;
    type(ed, "git log\r");
    resetLine(ed);
    type(ed, "git log\r");
    resetLine(ed);
    type(ed, "\r");
    assert(ed.history.size() == 1);
}

void ctrl_c_and_ctrl_d_quit() {
    LineEditor ed;
    assert(type(ed, "abc\x03") == EditResult::Quit);
    LineEditor empty;
    assert(type(empty, "\x04") == EditResult::Quit);
    LineEditor notEmpty;
    assert(type(notEmpty, "ab" + kLeft + "\x04") == EditResult::Continue);
    assert(notEmpty.buffer == "a");  // Ctrl-D mid-line deletes instead
}

void multibyte_letters_move_as_one() {
    LineEditor ed;
    type(ed, "caf\xc3\xa9" + kLeft + "X");  // "café", Left, X
    assert(ed.buffer == "cafX\xc3\xa9");
    type(ed, kRight + "\x7f");               // Backspace removes the whole é
    assert(ed.buffer == "cafX");
}

}  // namespace

int runInputTests() {
    int passed = 0;
    std::cout << "Input tests:\n";
    RUN(arrow_keys_decode_to_keys_not_text);
    RUN(arrows_never_end_up_in_the_line);
    RUN(left_arrow_then_type_inserts_in_middle);
    RUN(backspace_and_delete);
    RUN(home_and_end_keys);
    RUN(up_and_down_browse_history);
    RUN(history_skips_blanks_and_repeats);
    RUN(ctrl_c_and_ctrl_d_quit);
    RUN(multibyte_letters_move_as_one);
    return passed;
}
