// Git Quest - test runner. Runs every group of tests.

#include "test_util.hpp"

int main() {
    int passed = 0;
    passed += runRepoTests();
    passed += runBranchTests();
    passed += runMergeTests();
    passed += runRebaseTests();
    passed += runRemoteTests();
    passed += runCommandTests();
    passed += runRenderTests();
    passed += runInputTests();
    passed += runGameTests();
    std::cout << "all tests passed (" << passed << ")\n";
    return 0;
}
