#include "weapon.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
template <typename Number> Number readNumber(std::istream &input) {
    std::string token;
    if (!std::isspace(input.peek()) || !(input >> token))
        throw std::invalid_argument("числовые поля должны разделяться пробелами");
    Number value{};
    const auto end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::invalid_argument("некорректное число: " + token.substr(0, 20));
    return value;
}

void validate(const Weapon &gun) {
    if (gun.name.find_first_not_of(' ') == std::string::npos || gun.name.size() > 36 ||
        std::any_of(gun.name.begin(), gun.name.end(), [](unsigned char ch) { return ch < 32; }))
        throw std::invalid_argument("некорректное имя орудия");
    if (gun.shots < 1 || gun.shots > 9)
        throw std::invalid_argument("нужно от 1 до 9 снарядов");
    if (gun.damage < 1 || gun.damage > 100)
        throw std::invalid_argument("урон вне диапазона 1–100");
    if (!std::isfinite(gun.cooldown) || gun.cooldown < 0.05f || gun.cooldown > 5)
        throw std::invalid_argument("интервал вне диапазона 0.05–5 с");
}
} // namespace

Weapon WeaponParser::parse(const std::string &line) const {
    std::istringstream input(line);
    Weapon gun{};
    std::string type, extra;
    if (!(input >> type) || type != "weapon")
        throw std::invalid_argument("ожидался тип weapon");
    input >> std::ws;
    if (input.peek() != '"' || !(input >> std::quoted(gun.name)))
        throw std::invalid_argument("нужны кавычки вокруг имени");
    gun.shots = readNumber<int>(input);
    gun.damage = readNumber<int>(input);
    gun.cooldown = readNumber<float>(input);
    if (input >> extra)
        throw std::invalid_argument("лишние данные");
    validate(gun);
    return gun;
}

std::vector<Weapon> Arsenal::read(std::istream &source) {
    std::vector<Weapon> guns;
    WeaponParser parser;
    std::string line;
    int number = 0;
    while (std::getline(source, line)) {
        ++number;
        if (line.find_first_not_of(" \r\t") == std::string::npos)
            continue;
        try {
            auto gun = parser.parse(line);
            for (const auto &other : guns)
                if (gun.name == other.name)
                    throw std::invalid_argument("повтор имени");
            guns.push_back(gun);
        } catch (const std::invalid_argument &error) {
            throw std::invalid_argument("строка " + std::to_string(number) + ": " + error.what());
        }
    }
    if (source.bad())
        throw std::runtime_error("ошибка чтения");
    if (guns.empty())
        throw std::invalid_argument("пустой арсенал");
    return guns;
}
