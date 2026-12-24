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

int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::string type;
        Weapon gun{};
        input >> type;
        input >> std::quoted(gun.name);
        input >> gun.shots >> gun.damage >> gun.cooldown;
        std::cout << gun.name << " | " << gun.shots << " x " << gun.damage
                  << " | " << gun.cooldown << " с\n";
    }
}
