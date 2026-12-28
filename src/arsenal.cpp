#include "arsenal.hpp"
#include "weapon.hpp"

#include <fstream>

int runArsenal(const std::filesystem::path &path, std::istream &input, std::ostream &out,
               std::ostream &err) {
    try {
        std::ifstream file;
        if (!path.empty()) {
            file.open(path);
            if (!file)
                throw std::runtime_error("не удалось открыть файл");
        }
        for (const auto &gun : Arsenal::read(!path.empty() ? file : input))
            out << gun.name << " | " << gun.shots << " x " << gun.damage << " | "
                << gun.cooldown << " с\n";
        return 0;
    } catch (const std::exception &error) {
        err << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
