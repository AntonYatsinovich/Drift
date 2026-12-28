#include "settings.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {
struct Option {
    const char *key;
    int Settings::*field;
    std::vector<int> values;
};

// Порядок соответствует строкам на экране настроек. Список орудий зависит от weapons.txt.
const Option options[] = {
    {"fullscreen", &Settings::fullscreen, {0, 1}},
    {"fps", &Settings::fps, {30, 60, 90, 120, 144, 165, 240}},
    {"aim_size", &Settings::aimSize, {6, 9, 13, 17}},
    {"radar", &Settings::radar, {0, 1}},
    {"auto_fire", &Settings::autoFire, {0, 1}},
    {"hull", &Settings::hull, {3, 5, 7}},
    {"first_weapon", &Settings::firstWeapon, {}},
    {"wave_percent", &Settings::wavePercent, {75, 100, 125, 150}},
    {"seed", &Settings::seed, {0, 1, 2, 3, 4, 5}},
};
} // namespace

Settings Settings::read(std::istream &input) {
    Settings result;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string key, extra;
        int value;
        if (!(row >> key >> value) || (row >> extra))
            continue;
        for (const auto &option : options) {
            const auto &v = option.values;
            if (key == option.key && (v.empty() ? value >= 0 :
                                      std::find(v.begin(), v.end(), value) != v.end()))
                result.*option.field = value;
        }
    }
    return result;
}

void Settings::write(std::ostream &out) const {
    for (const auto &option : options)
        out << option.key << ' ' << this->*option.field << '\n';
}

void Settings::change(int row, int direction, int weaponCount) {
    if (row < 0 || row >= int(std::size(options)))
        return;
    const auto &option = options[row];
    auto &value = this->*option.field;
    const auto &v = option.values;
    int count = v.empty() ? weaponCount : int(v.size());
    if (count < 1)
        return;
    int index = v.empty() ? value : int(std::find(v.begin(), v.end(), value) - v.begin());
    if (index < 0 || index >= count)
        index = 0;
    index = (index + (direction < 0 ? count - 1 : 1)) % count;
    value = v.empty() ? index : v[index];
}

Game Settings::newGame(std::vector<Weapon> weapons, unsigned randomSeed) const {
    // Переносим выбранное орудие в начало, сохраняя порядок остальных.
    if (firstWeapon > 0 && size_t(firstWeapon) < weapons.size())
        std::rotate(weapons.begin(), weapons.begin() + firstWeapon, weapons.begin() + firstWeapon + 1);
    Game game(std::move(weapons), seed ? unsigned(seed) : randomSeed);
    game.ship.hull = game.ship.maxHull = hull;
    game.waveRate = wavePercent / 100.f;
    return game;
}

std::filesystem::path settingsPath() {
#ifdef _WIN32
    if (auto base = _wgetenv(L"LOCALAPPDATA"))
        return std::filesystem::path(base) / "Drift" / "settings.cfg";
#else
#ifndef __APPLE__
    if (auto config = std::getenv("XDG_CONFIG_HOME"))
        return std::filesystem::path(config) / "Drift/settings.cfg";
#endif
    if (auto home = std::getenv("HOME")) {
#ifdef __APPLE__
        return std::filesystem::path(home) / "Library/Application Support/Drift/settings.cfg";
#else
        return std::filesystem::path(home) / ".config/Drift/settings.cfg";
#endif
    }
#endif
    return {};
}

bool saveSettings(const Settings &settings, const std::filesystem::path &path) {
    std::error_code error;
    if (path.empty())
        return false;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return false;
    auto tmp = path;
    tmp += ".tmp";
    std::ofstream out(tmp);
    settings.write(out);
    out.close();
    if (!out)
        return false;
    std::filesystem::rename(tmp, path, error);
    return !error;
}
