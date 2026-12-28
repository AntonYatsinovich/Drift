#include "check.hpp"
#include "suite.hpp"
#include "weapon.hpp"

#include <sstream>

void expectError(const std::string &line, const std::string &message) {
    std::istringstream input(line);
    try {
        Arsenal::read(input);
    } catch (const std::invalid_argument &error) {
        CHECK(std::string(error.what()).find(message) != std::string::npos);
        return;
    }
    CHECK(false);
}

void checkWeapons() {
    std::istringstream input("  weapon   \"Луч 2\"  1 1 0.05  \r\n\nweapon \"Веер\" 9 100 5");
    auto guns = Arsenal::read(input);
    CHECK(guns.size() == 2);
    CHECK(guns[0].name == "Луч 2" && guns[0].shots == 1 && guns[0].cooldown == 0.05f);
    CHECK(guns[1].damage == 100 && guns[1].shots == 9 && guns[1].cooldown == 5);
    expectError(" \n\t", "пустой");
    expectError("\nlaser", "строка 2");
    expectError("weapon X", "кавычки");
    expectError("weapon \"X", "кавычки");
    expectError("weapon \" \" 1 1 1", "имя");
    const std::string base = "weapon \"A\" ";
    expectError(base + "1 1 1\n" + base + "1 1 1", "повтор");
    expectError(base + "1 1.5", "некорректное число");
    expectError(base + "1+2 0.3", "некорректное число");
    expectError(base + "1 1 1 extra", "лишние");
    for (auto line : {"0 1 1", "10 1 1", "1 -1 1", "1 101 1", "1 1 0.049", "1 1 6", "a", "1 1 nan",
                      "1 1", "1 1 0.3s", "1 2 1e999"})
        expectError(base + line, "строка 1");
}
