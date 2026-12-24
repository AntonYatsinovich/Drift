#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

struct Weapon {
    std::string name;
    int shots;
    int damage;
    float cooldown;
};

Weapon parseWeapon(const std::string &line) {
    std::istringstream input(line);
    std::string type;
    Weapon gun{};
    input >> type >> std::quoted(gun.name) >> gun.shots >> gun.damage >> gun.cooldown;
    return gun;
}

void printWeapon(std::ostream &out, const Weapon &gun) {
    out << gun.name << " | " << gun.shots << " x " << gun.damage << " | " << gun.cooldown << " с\n";
}

int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        printWeapon(std::cout, parseWeapon(line));
    }
}
