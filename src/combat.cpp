#include "game.hpp"
#include <algorithm>

namespace {
using Type = EnemyType;

// Прицельные атаки начинаются, только когда противник виден вне верхней панели.
bool inSight(Vec delta) { return std::abs(delta.x) < 604 && delta.y < 250 && delta.y > -320; }

// Когда цель уходит из кадра, враг догоняет её вместо кружения за границей экрана.
Vec strafe(Vec delta, float orbit, float distance, float speed) {
    Vec forward = delta.unit();
    Vec side{-forward.y, forward.x};
    if (!inSight(delta))
        return forward * (speed * 1.35f);
    return forward * std::clamp((delta.length() - distance) * 1.6f, -speed, speed) +
           side * (orbit * speed * .48f);
}

Type member(int wave, int group, int slot) {
    if (wave >= 6 && slot == 0 && group % 3 == 0)
        return Type::Bomber;
    if (slot == 0) {
        if (wave >= 4 && (group % 3 == 0 || (wave >= 6 && group % 3 == 2)))
            return Type::Sniper;
        if (wave >= 3 && group % 3 == 1)
            return Type::Lancer;
        if (wave >= 2 && (group % 2 == 0 || wave >= 4))
            return Type::Gunner;
    }
    if (wave >= 3 && slot == 1 && group % 3 == 0)
        return Type::Lancer;
    if (wave >= 9 && slot == 2 && group % 2 == 0)
        return Type::Sniper;
    if (wave >= 6 && slot == 2 && group % 2 == 1)
        return Type::Gunner;
    return Type::Hunter;
}
} // namespace

int Enemy::bounty() const {
    switch (type) {
    case Type::Hunter:
        return 14;
    case Type::Gunner:
        return 18;
    case Type::Lancer:
        return 22;
    case Type::Sniper:
        return 26;
    case Type::Bomber:
        return 32;
    case Type::Flagship:
        return 110;
    }
    return 0;
}

void Game::nextWave() {
    ++wave;
    waveTime = 0;
    group = 0;
    spawnTimer = 0;
}

void Game::spawn(EnemyType type, float angle) {
    int armor = wave - 1 + std::max(0, wave - 5) / 2;
    int hp = 3 + armor;
    if (type == Type::Gunner || type == Type::Lancer)
        hp += 1;
    if (type == Type::Sniper)
        hp += 2;
    if (type == Type::Bomber)
        hp += 4;
    if (type == Type::Flagship)
        hp = 165 + (wave / 5 - 1) * 195;
    // Радиус больше половины диагонали игрового экрана даже с учётом корпуса.
    Enemy enemy{ship.pos + direction(angle) * 800, type, hp};
    enemy.orbit = random(0, 1) < .5f ? -1.f : 1.f;
    enemy.reload = random(.55f, 1.3f);
    enemies.push_back(enemy);
}

void Game::spawnGroup() {
    // Группы заходят наперерез, а их ведомые — с флангов.
    const bool moving = ship.velocity.length() > 110;
    float angle = moving ? ship.velocity.angle() + random(-.65f, .65f) : random(0, tau);
    if (bossWave() && group == 0) {
        spawn(Type::Flagship, angle);
        ++group;
        spawnTimer = 6;
        return;
    }
    const int limit = std::min(20, 5 + wave);
    int size = 1;
    if (wave >= 2 && (group % 2 == 0 || wave >= 4))
        ++size;
    if (wave >= 6 && group % 2 == 1)
        ++size;
    if (wave >= 9 && (group % 3 == 0 || wave >= 12))
        ++size;
    if (bossWave())
        size = std::min(size, 1 + wave / 10);
    for (int i = 0; i < size && int(enemies.size()) < limit; ++i) {
        float offset = i == 0 ? 0 : (i % 2 ? 1.f : -1.f) * random(1.25f, 2.65f);
        if (i == 3)
            offset = tau / 2;
        spawn(member(wave, group, i), angle + offset);
    }
    ++group;
    spawnTimer = std::max(1.45f, 4.6f - .3f * wave);
    if (bossWave())
        spawnTimer += 1.2f;
}

void Game::volley(const Enemy &enemy, Vec aim, int count, float spread, float speed) {
    for (int i = 0; i < count; ++i) {
        float offset = (i - (count - 1) * .5f) * spread;
        Vec ray = direction(aim.angle() + offset);
        shots.push_back({enemy.pos + ray * enemy.radius(), ray * speed, 1, true, 2.8f});
    }
}

Vec Game::steer(Enemy &enemy, Vec delta) {
    const int rank = std::min(12, wave - 1);
    const Vec forward = delta.unit();
    const float range = delta.length();
    const bool visible = inSight(delta);
    const float speed = 142 + 13 * rank;
    if (enemy.charge > 0) {
        enemy.charge -= step;
        return enemy.lockedAim * 820;
    }
    // Фиксируем линию до атаки. После предупреждения враг уже не доворачивает.
    if (enemy.warning > 0) {
        enemy.warning -= step;
        if (enemy.warning <= 0) {
            if (enemy.type == Type::Lancer) {
                enemy.charge = .61f;
                enemy.reload = 2.65f;
            } else {
                volley(enemy, enemy.lockedAim, 1, 0, 850);
                enemy.reload = std::max(1.25f, 2.4f - .09f * rank);
            }
        }
        return {};
    }

    switch (enemy.type) {
    case Type::Hunter: {
        float lead = std::min(.55f, range / 650) * std::min(1.f, .15f * rank);
        return (delta + ship.velocity * lead).unit() * (112 + 18 * rank);
    }
    case Type::Gunner: {
        if (visible && range < 500 && enemy.reload <= 0) {
            float shotSpeed = 267 + 15 * rank;
            float lead = std::min(range / shotSpeed, .12f * rank);
            Vec aim = delta + ship.velocity * lead;
            volley(enemy, aim, wave >= 8 ? 5 : wave >= 4 ? 3 : 1, .23f, shotSpeed);
            enemy.reload = std::max(1.05f, 2.2f - .11f * rank);
        }
        return strafe(delta, enemy.orbit, 245, speed);
    }
    case Type::Lancer:
    case Type::Sniper: {
        bool lancer = enemy.type == Type::Lancer;
        if (visible && enemy.reload <= 0 && range < (lancer ? 405 : 625)) {
            float lead = std::min(.86f, .14f + .085f * rank);
            enemy.lockedAim = (delta + ship.velocity * lead).unit();
            if (enemy.lockedAim.length() == 0)
                enemy.lockedAim = forward;
            enemy.warning = lancer ? .62f : 1.05f;
            return {};
        }
        return strafe(delta, enemy.orbit, lancer ? 185 : 390, lancer ? speed * 1.35f : speed);
    }
    case Type::Bomber: {
        if (visible && enemy.reload <= 0) {
            Vec prediction = ship.pos + ship.velocity.unit() *
                                            (std::min(ship.velocity.length(), ship.speed) * .72f);
            float radius = std::min(124.f, 88.f + 3 * (wave - 6));
            strikes.push_back({prediction, radius});
            if (wave >= 11) {
                Vec side = direction(ship.velocity.angle() + tau / 4) * radius * 1.6f;
                strikes.push_back({prediction + side * enemy.orbit, radius});
                if (wave >= 16)
                    strikes.push_back({prediction - side * enemy.orbit, radius});
            }
            enemy.reload = 3.4f;
        }
        return strafe(delta, enemy.orbit, 350, speed);
    }
    case Type::Flagship: {
        bool fury = enemy.enraged();
        if (visible && enemy.reload <= 0) {
            if (enemy.volleys++ % 2 == 0) {
                volley(enemy, delta + ship.velocity * .35f, fury ? 7 : 5, .21f, 320 + rank * 7);
            } else {
                int count = fury ? 18 : 12;
                volley(enemy, direction(enemy.volleys * .33f), count, tau / count,
                       fury ? 250 : 195);
            }
            enemy.orbit *= -1;
            enemy.reload = fury ? .94f : 1.55f;
        }
        // Флагман не исчезает при бегстве и может догнать даже улучшенный корабль.
        if (!visible)
            return forward * std::clamp(340.f + (range - 380) * .8f, 340.f, 760.f);
        return strafe(delta, enemy.orbit, fury ? 185 : 265, fury ? 285 : 205);
    }
    }
    return {};
}

void Game::updateStrikes() {
    for (auto &strike : strikes) {
        float before = strike.timer;
        strike.timer -= step;
        if (before > 0 && strike.timer <= 0) {
            if ((strike.pos - ship.pos).length() < strike.radius)
                hurt(strike.pos);
            burst(strike.pos, 14);
        }
    }
    strikes.erase(std::remove_if(strikes.begin(), strikes.end(),
                                 [](const Strike &s) { return s.timer < -.16f; }),
                  strikes.end());
}

void Game::updateEnemies() {
    if (!bossWave()) {
        float bonus = std::min(.6f, (ship.level - 1) * .045f + ship.pos.length() / 25000);
        waveTime += step * waveRate * (1 + bonus);
        if (waveTime >= waveDuration)
            nextWave();
    }
    spawnTimer -= step * waveRate;
    if (spawnTimer <= 0)
        spawnGroup();
    for (auto &enemy : enemies) {
        enemy.flash -= step;
        enemy.reload -= step;
        Vec velocity = steer(enemy, ship.pos - enemy.pos);
        enemy.pos = enemy.pos + velocity * step;
        Vec delta = ship.pos - enemy.pos;
        if (delta.length() < enemy.radius() + 11) {
            hurt(enemy.pos);
            if (enemy.charge <= 0 && enemy.warning <= 0)
                enemy.pos = enemy.pos - delta.unit() * 54;
        }
    }
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                                 [this](const Enemy &enemy) {
                                     return !enemy.isBoss() &&
                                            (enemy.pos - ship.pos).length() > 1550;
                                 }),
                  enemies.end());
}
