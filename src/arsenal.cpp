#include "weapon.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char **argv) {
    try {
        std::ifstream file;
        if (argc > 1) {
            file.open(argv[1]);
            if (!file)
                throw std::runtime_error("не удалось открыть файл");
        }
        for (const auto &gun : Arsenal::read(argc > 1 ? file : std::cin))
            std::cout << gun.name << " | " << gun.shots << " x " << gun.damage << " | "
                      << gun.cooldown << " с\n";
    } catch (const std::exception &error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
