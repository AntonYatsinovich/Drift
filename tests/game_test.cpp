#include "check.hpp"
#include "suite.hpp"
#include "game.hpp"
#include "settings.hpp"
#include <sstream>

namespace {
const std::vector<Weapon> guns{{"A", 1, 1, .18f}, {"B", 3, 2, .3f}};

Game emptyWorld() {
    Game game(guns, 17);
    game.enemies.clear();
    for (auto &pair : game.sectors)
        pair.second.rocks.clear();
    return game;
}

void combat() {
    auto game = emptyWorld();
    auto &rocks = game.sectors.at({0, 0}).rocks;
    rocks.push_back({{110, 0}, {}, 48, 0, 0, 1});
    game.tick({{}, {1, 0}, true});
    for (int i = 0; i < 18; ++i)
        game.tick({});
    CHECK(game.mined == 1 && game.ship.xp == 12 && rocks.size() == 2);
    game.enemies.push_back({{0, 80}, EnemyType::Hunter, 1});
    for (int i = 0; i < 30; ++i)
        game.tick({{}, {0, 1}, true});
    CHECK(game.mode == Mode::Upgrade && game.kills == 1);
    CHECK(game.ship.level == 2 && game.ship.xp == 8);
    float time = game.time;
    game.choose(-1);
    game.choose(3);
    game.tick({});
    CHECK(game.time == time && game.mode == Mode::Upgrade);
    game.choose(0);
    CHECK(game.gun().shots == 3 && game.mode == Mode::Flight);
    game.tick({{}, {}, false, false, true});
    CHECK(game.gun().shots == 1);
}

void travel() {
    auto game = emptyWorld();
    auto &station = game.sectors.at({0, 0});
    game.ship.pos = station.station;
    game.tick({});
    CHECK(!station.used);
    game.ship.hull = 2;
    game.tick({});
    CHECK(station.used && game.ship.hull == 5);
    game.ship.hull = 4;
    game.tick({{1, 0}, {}, false, true});
    CHECK(game.ship.hull == 4 && game.ship.boost > 0);
    game.tick({{1, 0}, {}, false, true});
    CHECK(game.ship.dash < dashDelay);
    for (int i = 0; i < 510; ++i)
        game.tick({{1, 0}, {}});
    CHECK(game.cell().first == 1 && game.sectors.size() > 9);
    for (int i = 0; i < 520; ++i)
        game.tick({{-1, 0}, {}});
    CHECK(game.cell() == Cell(0, 0) && game.sectors.at({0, 0}).used);
}

void death() {
    auto game = emptyWorld();
    game.ship.hull = 1;
    game.ship.xp = game.ship.threshold();
    game.shots.push_back({{}, {}, 1, true, 1});
    game.tick({});
    CHECK(game.mode == Mode::Dead && game.ship.hull == 0);
    float time = game.time;
    game.choose(1);
    game.tick({{1, 0}, {}, true});
    CHECK(game.time == time && game.mode == Mode::Dead);
    game = Game(guns, 18);
    CHECK(game.ship.level == 1 && game.ship.hull == 5 && game.ship.xp == 0 &&
          game.ship.unlocked == 1);
}

void shooter() {
    auto game = emptyWorld();
    game.enemies.push_back({{280, 0}, EnemyType::Gunner, 4, 0});
    game.tick({});
    CHECK(game.shots.size() == 1 && game.shots.front().hostile);
    for (int i = 0; i < 140; ++i)
        game.tick({});
    CHECK(game.ship.hull == 4);
    game.shots.push_back({game.ship.pos, {}, 1, true, 1});
    game.tick({});
    CHECK(game.ship.hull == 4);
}

void upgrades() {
    auto game = emptyWorld();
    for (auto module :
         {Module::Hull, Module::Thruster, Module::Power, Module::Rate, Module::Salvage}) {
        game.ship.xp = game.ship.threshold();
        game.tick({});
        CHECK(game.mode == Mode::Upgrade);
        game.offers[1] = module;
        game.choose(1);
    }
    CHECK(game.ship.hull == 6 && game.ship.maxHull == 6 && game.ship.speed == 350);
    CHECK(game.ship.damageBonus == 1 && game.ship.xpBonus == 2 && game.ship.fireRate == 1.25f);
    game.tick({{}, {1, 0}, true});
    CHECK(game.shots[0].damage == 2 && game.ship.reload < game.gun().cooldown);
}

void configuration() {
    std::istringstream input(
        "hull 7\nseed 2\nwave_percent 150\nfirst_weapon 1\nauto_fire 1\nradar 0\n"
        "fps -30\naim_size 6px\nfullscreen 3\nhull 5 extra\n");
    Settings options = Settings::read(input);
    CHECK(options.hull == 7 && options.fps == 120 && options.aimSize == 9 && !options.fullscreen);
    std::stringstream saved;
    options.write(saved);
    auto restored = Settings::read(saved);
    CHECK(restored.autoFire && !restored.radar && restored.firstWeapon == 1);
    auto a = restored.newGame(guns, 999);
    auto b = restored.newGame(guns, 1);
    CHECK(a.ship.hull == 7 && a.ship.maxHull == 7 && a.waveRate == 1.5f);
    CHECK(a.gun().name == "B" && a.weapons[1].name == "A" && a.ship.unlocked == 1);
    CHECK(a.sectors.at({1, 0}).station.x == b.sectors.at({1, 0}).station.x);
    a.tick({});
    CHECK(a.waveTime == step * 1.5f);
    restored.change(6, 1, 2);
    CHECK(restored.firstWeapon == 0 && a.gun().name == "B");
    restored.firstWeapon = 20;
    CHECK(restored.newGame(guns, 1).gun().name == "A");
    restored.change(1, -1, 2);
    CHECK(restored.fps == 90);
    CHECK(Settings{}.newGame(guns, 2).ship.hull == 5);
}

void stress() {
    for (unsigned seed = 0; seed < 8; seed++) {
        Game game(guns, seed);
        for (int i = 0; i < 5000 && game.mode != Mode::Dead; ++i) {
            if (game.mode == Mode::Upgrade) {
                CHECK(game.offers[0] != game.offers[1] && game.offers[1] != game.offers[2] &&
                      game.offers[0] != game.offers[2]);
                game.choose(i % 3);
            }
            game.tick({direction(i * .001f), direction(i * .01f) * 200, true, i % 360 == 0,
                       i % 500 == 0});
            CHECK(game.ship.hull >= 0 && game.ship.hull <= game.ship.maxHull);
            CHECK(game.ship.equipped < game.ship.unlocked && game.ship.unlocked <= guns.size());
        }
    }
}
} // namespace

void checkSimulation() {
    combat();
    travel();
    death();
    shooter();
    upgrades();
    configuration();
    stress();
}
