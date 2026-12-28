#include "suite.hpp"
#include <iostream>

int main(int argc, char **argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    auto tests = startTests(argc > 2 ? argv[2] : DRIFT_DATA_DIR "/weapons.txt");
    int count = 0;
    for (const auto &test : tests.cases) {
        if (!filter.empty() && filter != test.id && "defense." + filter != test.id)
            continue;
        try {
            test.run();
            std::cout << "OK " << test.id << '\n';
            ++count;
        } catch (const std::exception &e) {
            std::cerr << test.id << " / " << e.what() << '\n';
            return 1;
        }
    }
    return count == 0 ? 2 : 0;
}
