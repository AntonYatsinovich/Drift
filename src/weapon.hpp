#pragma once

#include <iosfwd>
#include <string>
#include <vector>

/// Настройки одного орудия. Время между залпами задаётся в секундах.
struct Weapon {
    std::string name;
    int shots;
    int damage;
    float cooldown;
};

class WeaponParser {
  public:
    /// Собирает орудие из строки или выбрасывает std::invalid_argument.
    Weapon parse(const std::string &line) const;
};

class Arsenal {
  public:
    /// Первая запись задаёт стартовую пушку. Весь набор проверяется до начала игры.
    static std::vector<Weapon> read(std::istream &source);
};
