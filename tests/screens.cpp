#include "view.hpp"

#include <fstream>
#include <stdexcept>

namespace {
void snapshot(const View &view, const Game &game, Screen screen, const char *filename) {
    Vec pointer{926, 360};
    for (int i = 0; i < 5; ++i)
        view.draw(game, screen, pointer, "");
    Image frame = LoadImageFromScreen();
    bool ok = ExportImage(frame, filename);
    UnloadImage(frame);
    if (!ok)
        throw std::runtime_error(filename);
}
// Контрольный кадр позднего боя с заранее заданной расстановкой.
void battle(const View &view, Game game) {
    game.time = 136;
    game.wave = 10;
    game.ship.level = 15;
    game.ship.velocity = {185, 35};
    game.enemies = {{{286, -103}, EnemyType::Flagship, 360, 0},
                    {{-330, -110}, EnemyType::Lancer, 13, 0},
                    {{-220, 235}, EnemyType::Gunner, 12, 0},
                    {{390, 187}, EnemyType::Hunter, 12},
                    {{-465, 67}, EnemyType::Bomber, 18, 0}};
    game.enemies.front().hp = 155;
    for (int i = 0; i < 32; ++i)
        game.tick({{1, 0}, {286, -103}, true});
    snapshot(view, game, Screen::Playing, "build/battle.png");
}
} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "Drift / screenshots");
    {
        View view;
        std::ifstream input("data/weapons.txt");
        Game game(Arsenal::read(input), 42);
        snapshot(view, game, Screen::Menu, "build/menu.png");
        battle(view, game);
        for (int i = 0; i < 154; ++i)
            game.tick({{}, {1, 0}, true});
        snapshot(view, game, Screen::Playing, "build/flight.png");
        snapshot(view, game, Screen::Paused, "build/pause.png");
        for (int i = 0; i < 1200 && game.mode == Mode::Flight; ++i) {
            Vec aim{1000, 0};
            for (const auto &rock : game.sectors.at(game.cell()).rocks)
                if (rock.pos.length() < aim.length())
                    aim = rock.pos;
            game.tick({{}, aim, true});
        }
        if (game.mode != Mode::Upgrade)
            throw std::runtime_error("Ожидался выбор модуля");
        snapshot(view, game, Screen::Upgrade, "build/modules.png");
        game.choose(0);
        for (int i = 0; i < 10000 && game.mode == Mode::Flight; ++i)
            game.tick({});
        if (game.mode != Mode::Dead)
            throw std::runtime_error("Ожидалась гибель корабля");
        snapshot(view, game, Screen::Results, "build/results.png");
    }
    CloseWindow();
}
