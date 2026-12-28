#include "suite.hpp"
#include <algorithm>
#include <iostream>

int main(int argc, char **argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    auto tests = startTests(argc > 2 ? argv[2] : DRIFT_DATA_DIR "/weapons.txt");
    auto &cases = tests.cases;
    if (!filter.empty())
        cases.erase(std::remove_if(cases.begin(), cases.end(), [&](const TestCase &test) {
            return filter != test.id && "defense." + filter != test.id;
        }), cases.end());
    if (cases.empty())
        return 2;
    while (tests.running())
        tests.advance();
    std::cout << tests.log();
    return tests.passed == tests.done ? 0 : 1;
}
