#include "arsenal.hpp"
#include <iostream>

int main(int argc, char **argv) {
    return runArsenal(argc > 1 ? argv[1] : "", std::cin, std::cout, std::cerr);
}
