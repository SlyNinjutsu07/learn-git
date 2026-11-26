// Git Quest - entry point.
// Part 1: a simple read-echo loop. Later parts replace the echo with
// real command handling and the game loop.

#include <iostream>
#include <string>

int main() {
    std::cout << "Welcome to Git Quest! Type 'quit' to exit.\n";

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;

        // getline fails on end-of-input (Ctrl-D), so treat that like quit.
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        if (line == "quit") {
            break;
        }
        if (line.empty()) {
            continue;  // just show the prompt again
        }
        std::cout << "You typed: " << line << "\n";
    }

    std::cout << "Bye!\n";
    return 0;
}
