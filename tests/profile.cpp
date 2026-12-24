#include "weapon.hpp"

#include <chrono>
#include <iostream>

int main() {
    WeaponParser parser;
    const std::string line = R"(weapon "Двойной импульс" 2 3 0.25)";
    const auto start = std::chrono::steady_clock::now();
    int total = 0;
    for (int i = 0; i < 100000; ++i)
        total += parser.parse(line).damage;
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << std::chrono::duration<double, std::milli>(elapsed).count() << " ms\n";
    return total == 300000 ? 0 : 1;
}
