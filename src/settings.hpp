#pragma once

#include "game.hpp"
#include <filesystem>
#include <iosfwd>

// Сохраняются только предпочтения. Данные текущего корабля и мира здесь отсутствуют.
struct Settings {
    int fullscreen = 0, fps = 120, aimSize = 9, radar = 1, autoFire = 0;
    int hull = 5, firstWeapon = 0, wavePercent = 100, seed = 0;

    static Settings read(std::istream &input);
    void write(std::ostream &out) const;
    void change(int row, int direction, int weaponCount);
    Game newGame(std::vector<Weapon> weapons, unsigned randomSeed) const;
};

std::filesystem::path settingsPath();
bool saveSettings(const Settings &settings, const std::filesystem::path &path);
