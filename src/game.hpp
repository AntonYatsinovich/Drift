#pragma once

#include "weapon.hpp"

#include <array>
#include <cmath>
#include <map>
#include <random>
#include <utility>
#include <vector>

constexpr float tau = 6.283185307f;
constexpr float step = 1.f / 120;
constexpr float sectorWidth = 1440;
constexpr float dashDelay = 2.4f;

struct Vec {
    float x = 0, y = 0;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y}; }
    Vec operator-(Vec b) const { return {x - b.x, y - b.y}; }
    Vec operator*(float s) const { return {x * s, y * s}; }
    float length() const { return std::sqrt(x * x + y * y); }
    Vec unit() const {
        float n = length();
        return n > 0 ? *this * (1 / n) : Vec{};
    }
    float angle() const { return std::atan2(y, x); }
};
inline Vec direction(float angle) { return {std::cos(angle), std::sin(angle)}; }

struct Controls {
    Vec move, aim;
    bool fire = false, dash = false, cycle = false;
};

struct Ship {
    Vec pos, velocity, aim{1, 0};
    int hull = 5, maxHull = 5, level = 1, xp = 0;
    float speed = 305, reload = 0, invulnerable = 0, dash = 0, boost = 0;
    float fireRate = 1;
    int damageBonus = 0, xpBonus = 0;
    size_t equipped = 0, unlocked = 1;
    int threshold() const { return 18 + (level - 1) * 12; }
};

struct Rock {
    Vec pos, velocity;
    float radius, angle, spin;
    int hp;
    float flash = 0;
};

struct Sector {
    Vec center, station;
    bool used = false;
    std::vector<Rock> rocks;
};

struct Enemy {
    Vec pos;
    bool gunner;
    int hp;
    float reload = 1, flash = 0;
};

struct Shot {
    Vec pos, velocity;
    int damage;
    bool hostile;
    float life;
};

struct Spark {
    Vec pos, velocity;
    float life;
};

struct Popup {
    Vec pos;
    std::string label;
    float life = 1;
};

enum class Mode { Flight, Upgrade, Dead };
enum class Module { Weapon, Hull, Power, Thruster, Rate, Salvage };
using Cell = std::pair<int, int>;

/// Один забег. Все координаты мировые, графика и файловая система модели не требуются.
class Game {
  public:
    Game(std::vector<Weapon> guns, unsigned seed);
    /// Симуляция фиксированного шага. На экранах выбора и итогов время остановлено.
    void tick(const Controls &controls);
    void choose(int index);
    Cell cell() const;
    const Weapon &gun() const { return weapons[ship.equipped]; }

    Ship ship;
    Mode mode = Mode::Flight;
    std::vector<Weapon> weapons;
    std::array<Module, 3> offers{};
    float time = 0;
    int mined = 0, kills = 0;
    std::map<Cell, Sector> sectors;
    std::array<Cell, 9> nearby{};
    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<Spark> sparks;
    std::vector<Popup> popups;

  private:
    std::mt19937 rng;
    float spawnTimer = 5;
    float random(float low, float high);
    void loadSectors();
    void populate(Sector &sector, Cell id);
    Rock asteroid(Vec pos, float radius);
    void pilot(const Controls &controls);
    void fire();
    void updateEnemies();
    void updateSector(Sector &sector);
    void updateShots();
    void updateEffects();
    void burst(Vec pos, int count);
    void hurt(Vec source);
    void reward(Vec pos, int amount);
    void checkLevel();
};
