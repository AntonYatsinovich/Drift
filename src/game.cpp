#include "game.hpp"
#include <algorithm>
#include <stdexcept>

namespace {
template <typename T, typename Predicate> void removeIf(std::vector<T> &list, Predicate predicate) {
    list.erase(std::remove_if(list.begin(), list.end(), predicate), list.end());
}
bool touches(Vec a, Vec b, float radius) {
    Vec delta = a - b;
    return delta.x * delta.x + delta.y * delta.y < radius * radius;
}
} // namespace

Game::Game(std::vector<Weapon> guns, unsigned seed) : weapons(std::move(guns)), rng(seed) {
    if (weapons.empty())
        throw std::invalid_argument("Пустой арсенал");
    loadSectors();
    enemies.push_back({{540, -224}, false, 3});
}

float Game::random(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(rng);
}

Cell Game::cell() const {
    return {int(std::floor(ship.pos.x / sectorWidth + .5f)),
            int(std::floor(ship.pos.y / sectorWidth + .5f))};
}

Rock Game::asteroid(Vec pos, float radius) {
    return {pos,
            direction(random(0, tau)) * random(10, 32),
            radius,
            random(0, tau),
            random(-.5f, .5f),
            radius > 39   ? 6
            : radius > 22 ? 3
                          : 1};
}

void Game::populate(Sector &sector, Cell id) {
    sector.center = Vec{float(id.first), float(id.second)} * sectorWidth;
    sector.station = sector.center + direction(random(0, tau)) * 490;
    if (id == Cell{0, 0}) {
        sector.station = {-480, 209};
        sector.rocks.push_back(asteroid({263, 0}, 46));
        sector.rocks.push_back(asteroid({-240, -155}, 32));
    }
    for (int i = 0; i < 42; ++i) {
        Vec p = sector.center + Vec{random(-650, 650), random(-650, 650)};
        if (p.length() < 176 || touches(p, sector.station, 98))
            continue;
        bool overlap = std::any_of(sector.rocks.begin(), sector.rocks.end(), [p](const Rock &rock) {
            return touches(p, rock.pos, rock.radius + 65);
        });
        if (!overlap)
            sector.rocks.push_back(asteroid(p, random(14, 53)));
    }
}

void Game::loadSectors() {
    auto [x, y] = cell();
    int index = 0;
    for (int i = x - 1; i <= x + 1; ++i) {
        for (int j = y - 1; j <= y + 1; ++j) {
            Cell id{i, j};
            nearby[index++] = id;
            auto [it, created] = sectors.try_emplace(id);
            if (created)
                populate(it->second, id);
        }
    }
}

void Game::pilot(const Controls &controls) {
    ship.dash = std::max(0.f, ship.dash - step);
    ship.invulnerable -= step;
    ship.reload -= step;
    ship.boost -= step;
    if (controls.aim.length() > 0)
        ship.aim = controls.aim.unit();
    if (controls.cycle)
        ship.equipped = (ship.equipped + 1) % ship.unlocked;
    const Vec move = controls.move.unit();
    if (controls.dash && ship.dash <= 0) {
        ship.dash = dashDelay;
        ship.boost = .16f;
        ship.invulnerable = std::max(ship.invulnerable, .32f);
        ship.velocity = (move.length() > 0 ? move : ship.aim) * 920;
        burst(ship.pos, 12);
    }
    if (ship.boost <= 0)
        ship.velocity = ship.velocity + (move * ship.speed - ship.velocity) * (5.6f * step);
    const auto old = cell();
    ship.pos = ship.pos + ship.velocity * step;
    if (cell() != old)
        loadSectors();
    if (controls.fire && ship.reload <= 0)
        fire();
}

void Game::fire() {
    const auto &weapon = gun();
    ship.reload = weapon.cooldown / ship.fireRate;
    for (int n = 0; n < weapon.shots; ++n) {
        float offset = (n - (weapon.shots - 1) * .5f) * .13f;
        Vec aim = direction(ship.aim.angle() + offset);
        shots.push_back(
            {ship.pos + aim * 17, aim * 850, weapon.damage + ship.damageBonus, false, 1.14f});
    }
}

void Game::hurt(Vec source) {
    if (ship.invulnerable > 0 || ship.hull == 0)
        return;
    --ship.hull;
    ship.invulnerable = 1.35f;
    ship.velocity = (ship.pos - source).unit() * 350;
    burst(ship.pos, 20);
    if (!ship.hull)
        mode = Mode::Dead;
}

void Game::updateEnemies() {
    spawnTimer -= step;
    const float threat = std::min(1.f, time / 210 + ship.pos.length() / 25000);
    if (spawnTimer <= 0 && enemies.size() < 15) {
        spawnTimer = 5.f - 3.65f * threat;
        bool gunner = random(0, 1) < .45f;
        enemies.push_back({ship.pos + direction(random(0, tau)) * 790, gunner,
                           (gunner ? 4 : 3) + int(threat * 5)});
    }
    for (auto &enemy : enemies) {
        Vec delta = ship.pos - enemy.pos;
        float range = delta.length();
        Vec heading = delta.unit();
        enemy.flash -= step;
        enemy.reload -= step;
        Vec velocity = heading * (92 + threat * 90);
        if (enemy.gunner) {
            velocity =
                heading * std::clamp(range - 270, -120.f, 145.f) + Vec{-heading.y, heading.x} * 66;
            if (range < 520 && enemy.reload <= 0) {
                shots.push_back({enemy.pos, heading * 267, 1, true, 2.4f});
                enemy.reload = 2.1f - threat * .65f;
            }
        }
        enemy.pos = enemy.pos + velocity * step;
        if (range < 30) {
            hurt(enemy.pos);
            enemy.pos = enemy.pos - heading * 54;
        }
    }
    removeIf(enemies, [this](const Enemy &enemy) { return !touches(enemy.pos, ship.pos, 1550); });
}

void Game::reward(Vec pos, int amount) {
    amount += ship.xpBonus;
    ship.xp += amount;
    popups.push_back({pos, "+" + std::to_string(amount) + " XP"});
    burst(pos, 16);
}

void Game::updateShots() {
    for (auto &shot : shots) {
        shot.pos = shot.pos + shot.velocity * step;
        shot.life -= step;
        if (shot.hostile) {
            if (touches(shot.pos, ship.pos, 16)) {
                shot.life = 0;
                hurt(shot.pos);
            }
            continue;
        }
        for (auto &enemy : enemies) {
            if (enemy.hp <= 0 || !touches(shot.pos, enemy.pos, 21))
                continue;
            shot.life = 0;
            enemy.hp -= shot.damage;
            enemy.flash = .09f;
            burst(shot.pos, 4);
            if (enemy.hp <= 0) {
                ++kills;
                reward(enemy.pos, enemy.gunner ? 18 : 14);
            }
            break;
        }
    }
    removeIf(enemies, [](const Enemy &e) { return e.hp <= 0; });
}

void Game::updateSector(Sector &sector) {
    if (!sector.used && ship.hull < ship.maxHull && ship.hull > 0 &&
        touches(ship.pos, sector.station, 45)) {
        sector.used = true;
        ship.hull = ship.maxHull;
        popups.push_back({ship.pos + Vec{0, -28}, "РЕМОНТ"});
        burst(ship.pos, 18);
    }
    std::vector<Rock> fragments;
    for (auto &rock : sector.rocks) {
        rock.flash -= step;
        rock.angle += rock.spin * step;
        rock.pos = rock.pos + rock.velocity * step;
        const Vec offset = rock.pos - sector.center;
        // Каждый сектор хранит свои камни, даже когда игрок улетает далеко.
        if (std::abs(offset.x) > sectorWidth / 2 && offset.x * rock.velocity.x > 0)
            rock.velocity.x *= -1;
        if (std::abs(offset.y) > sectorWidth / 2 && offset.y * rock.velocity.y > 0)
            rock.velocity.y *= -1;
        if (touches(rock.pos, ship.pos, rock.radius + 9))
            hurt(rock.pos);
        for (auto &shot : shots) {
            if (shot.life <= 0 || shot.hostile || !touches(shot.pos, rock.pos, rock.radius + 2))
                continue;
            shot.life = 0;
            rock.hp -= shot.damage;
            rock.flash = .08f;
            burst(shot.pos, 3);
            if (rock.hp > 0)
                continue;
            ++mined;
            reward(rock.pos, rock.radius > 39 ? 12 : rock.radius > 22 ? 8 : 5);
            if (rock.radius > 39) {
                Vec axis = direction(rock.angle);
                for (int sign : {-1, 1}) {
                    Rock piece = asteroid(rock.pos + axis * (sign * 18.f), 17);
                    piece.velocity = axis * (sign * 68.f);
                    fragments.push_back(piece);
                }
            }
            break;
        }
    }
    removeIf(sector.rocks, [](const Rock &rock) { return rock.hp <= 0; });
    sector.rocks.insert(sector.rocks.end(), fragments.begin(), fragments.end());
}

void Game::burst(Vec pos, int count) {
    for (int i = 0; i < count; ++i)
        sparks.push_back({pos, direction(random(0, tau)) * random(25, 190), random(.12f, .46f)});
}

void Game::updateEffects() {
    for (auto &spark : sparks) {
        spark.pos = spark.pos + spark.velocity * step;
        spark.life -= step;
    }
    for (auto &popup : popups) {
        popup.pos.y -= step * 42;
        popup.life -= step;
    }
    removeIf(sparks, [](const Spark &s) { return s.life <= 0; });
    removeIf(popups, [](const Popup &p) { return p.life <= 0; });
}

void Game::checkLevel() {
    if (ship.xp < ship.threshold() || mode == Mode::Dead)
        return;
    ship.xp -= ship.threshold();
    ++ship.level;
    mode = Mode::Upgrade;
    std::vector<Module> pool{Module::Hull, Module::Power, Module::Salvage};
    if (ship.speed < 480)
        pool.push_back(Module::Thruster);
    if (ship.fireRate < 3)
        pool.push_back(Module::Rate);
    std::shuffle(pool.begin(), pool.end(), rng);
    if (ship.unlocked < weapons.size())
        pool.insert(pool.begin(), Module::Weapon);
    offers = {pool[0], pool[1], pool[2]};
}

void Game::choose(int index) {
    if (mode != Mode::Upgrade || index < 0 || index > 2)
        return;
    switch (offers[index]) {
    case Module::Weapon:
        ship.equipped = ship.unlocked++;
        break;
    case Module::Salvage:
        ship.xpBonus += 2;
        break;
    case Module::Power:
        ++ship.damageBonus;
        break;
    case Module::Hull:
        ++ship.maxHull;
        ship.hull = ship.maxHull;
        break;
    case Module::Thruster:
        ship.speed += 45;
        break;
    case Module::Rate:
        ship.fireRate += .25f;
        break;
    }
    mode = Mode::Flight;
    checkLevel();
}

void Game::tick(const Controls &controls) {
    if (mode != Mode::Flight)
        return;
    time += step;
    pilot(controls);
    updateEnemies();
    updateShots();
    for (auto id : nearby)
        updateSector(sectors.at(id));
    removeIf(shots, [](const Shot &shot) { return shot.life <= 0; });
    updateEffects();
    checkLevel();
}
