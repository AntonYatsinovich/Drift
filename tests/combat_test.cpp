#include "check.hpp"
#include "suite.hpp"
#include "game.hpp"
#include <algorithm>

namespace {
using Type = EnemyType;

Game arena() {
    Game g({{"Импульс", 1, 1, .18f}}, 42);
    g.enemies.clear();
    for (auto &pair : g.sectors)
        pair.second.rocks.clear();
    return g;
}

bool present(const Game &g, Type type) {
    return std::any_of(g.enemies.begin(), g.enemies.end(),
                       [type](const Enemy &e) { return e.type == type; });
}

void advance(Game &g, int ticks, Vec move = {}) {
    for (int i = 0; i < ticks; ++i)
        g.tick({move, {}});
}

void escalation() {
    Game g = arena();
    advance(g, 500);
    CHECK(g.wave == 1 && g.enemies.size() == 1 && present(g, Type::Hunter));
    for (auto type : {Type::Gunner, Type::Lancer, Type::Sniper, Type::Flagship}) {
        g.enemies.clear();
        g.waveTime = Game::waveDuration;
        g.tick({});
        CHECK(present(g, type));
        for (auto &enemy : g.enemies)
            CHECK(enemy.pos.length() > 760);
    }
    CHECK(g.wave == 5 && g.enemies.size() == 1);
    auto &boss = g.enemies.front();
    CHECK(boss.hp == boss.maxHp && !boss.enraged());
    boss.pos = {2000, 0};
    g.tick({});
    CHECK(g.enemies.size() == 1 && g.enemies.front().pos.x < 2000);
    g.ship.invulnerable = 60;
    advance(g, 3100);
    CHECK(g.wave == 5 && g.bossWave());
    CHECK(std::count_if(g.enemies.begin(), g.enemies.end(), [](auto &e) { return e.isBoss(); }) ==
          1);
    auto &flagship = g.enemies.front();
    g.shots.push_back({flagship.pos, {}, flagship.hp, false, 1});
    g.tick({});
    CHECK(g.wave == 6 && !present(g, Type::Flagship));
    CHECK(g.kills == 1 && g.mode == Mode::Upgrade);
    while (g.mode == Mode::Upgrade)
        g.choose(0);
    g.enemies.clear();
    advance(g, 490);
    CHECK(present(g, Type::Bomber));
}

void fixedDirection(Type type) {
    auto g = arena();
    g.enemies.push_back({{300, 0}, type, 8, 0});
    g.tick({});
    CHECK(g.enemies[0].warning > .5f && g.shots.empty());
    auto dodge = g;
    advance(g, 185);
    advance(dodge, 185, {0, 1});
    CHECK(g.ship.hull == 4 && dodge.ship.hull == 5);
    CHECK(dodge.enemies[0].lockedAim.x < -.99f);
    if (type == Type::Lancer)
        CHECK(dodge.enemies[0].pos.x < 0);
    else
        CHECK(dodge.shots.size() == 1 && std::abs(dodge.shots[0].velocity.y) < .001f);
}

void strikes() {
    auto g = arena();
    g.wave = 6;
    g.enemies.push_back({{330, 0}, Type::Bomber, 12, 0});
    g.tick({});
    CHECK(g.strikes.size() == 1 && g.strikes[0].pos.length() == 0);
    auto dodge = g;
    advance(g, 90);
    CHECK(g.ship.hull == 5);
    advance(g, 40);
    advance(dodge, 130, {0, 1});
    CHECK(g.ship.hull == 4 && g.strikes.empty());
    CHECK(dodge.ship.hull == 5 && dodge.strikes.empty());
    for (int wave : {11, 16}) {
        auto late = arena();
        late.wave = wave;
        late.enemies.push_back({{330, 0}, Type::Bomber, 12, 0});
        late.tick({});
        CHECK(late.strikes.size() == (wave == 11 ? 2u : 3u));
    }
}

void patterns() {
    auto g = arena();
    g.wave = 5;
    g.enemies.push_back({{280, 0}, Type::Flagship, 100, 0});
    auto &boss = g.enemies.front();
    for (int count : {5, 12, 7, 18}) {
        if (count == 7)
            boss.hp = 50;
        boss.reload = 0;
        g.shots.clear();
        g.tick({});
        CHECK(int(g.shots.size()) == count);
    }
    for (int wave : {2, 4, 8}) {
        auto encounter = arena();
        encounter.wave = wave;
        encounter.enemies.push_back({{280, 0}, Type::Gunner, 8, 0});
        encounter.tick({});
        CHECK(int(encounter.shots.size()) == (wave == 2 ? 1 : wave == 4 ? 3 : 5));
    }
}

void offscreen() {
    auto g = arena();
    for (auto type : {Type::Gunner, Type::Lancer, Type::Sniper, Type::Bomber, Type::Flagship})
        g.enemies.push_back({{0, -355}, type, 5, 0});
    g.tick({});
    CHECK(g.shots.empty() && g.strikes.empty());
    for (const auto &e : g.enemies)
        CHECK(e.warning == 0 && e.pos.y > -355);
}

void pacing() {
    auto slow = arena(), fast = arena();
    fast.ship.level = 12;
    advance(slow, 1900);
    advance(fast, 1900);
    CHECK(slow.wave == 1 && fast.wave == 2);
    fast.mode = Mode::Upgrade;
    float elapsed = fast.waveTime;
    advance(fast, 250);
    CHECK(fast.waveTime == elapsed);
    auto late = arena();
    late.wave = 19;
    late.ship.invulnerable = 60;
    advance(late, 2500);
    CHECK(late.enemies.size() <= 20);
}
} // namespace

void checkWaves() {
    escalation();
    fixedDirection(Type::Lancer);
    fixedDirection(Type::Sniper);
    strikes();
    patterns();
    offscreen();
    pacing();
}
