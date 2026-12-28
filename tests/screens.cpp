#include "view.hpp"

#include <fstream>
#include <stdexcept>
#include <sstream>

namespace {
void snapshot(const View &view, const Game &game, Screen screen, const char *filename,
              const TestRun &tests = {}, const OptionsPanel &options = {}) {
    Vec pointer{926, 360};
    for (int i = 0; i < 5; ++i)
        view.draw(game, screen, pointer, "", tests, options);
    Image frame = LoadImageFromScreen();
    bool ok = ExportImage(frame, filename);
    UnloadImage(frame);
    if (!ok)
        throw std::runtime_error(filename);
}
void checkLog(const TestRun &tests, const char *path, const char *expected) {
    std::ifstream input(path);
    std::ostringstream saved;
    saved << input.rdbuf();
    if (tests.saveFailed() || saved.str() != tests.log() ||
        tests.log().find(expected) == std::string::npos)
        throw std::runtime_error("Ошибка журнала тестов");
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
        OptionsPanel options;
        for (auto &gun : game.weapons)
            options.weaponNames.push_back(gun.name);
        snapshot(view, game, Screen::Settings, "build/settings.png", {}, options);
        snapshot(view, game, Screen::ConfirmExit, "build/exit.png");
        auto tests = startTests("data/weapons.txt");
        tests.beginLog("build/tests.log");
        while (tests.running())
            tests.advance();
        if (tests.passed != 18 || tests.done != 18)
            throw std::runtime_error("Сбой встроенных проверок");
        checkLog(tests, "build/tests.log", "Завершено  18/18  Успешно 18  Ошибок 0");
        tests.selected = 10;
        snapshot(view, game, Screen::Tests, "build/tests.png", tests);
        auto missing = startTests("data/absent.txt");
        missing.beginLog("build/tests-error.log");
        while (missing.running())
            missing.advance();
        if (missing.passed != 17 || missing.cases.at(missing.selected).id != std::string("cli.default"))
            throw std::runtime_error("Пропущена ошибка конфигурации");
        checkLog(missing, "build/tests-error.log", "[FAIL] cli.default");
        checkLog(missing, "build/tests-error.log", "не удалось открыть файл");
        snapshot(view, game, Screen::Tests, "build/tests-error.png", missing);

        auto partial = startTests("data/weapons.txt");
        partial.beginLog("build/tests-partial.log");
        partial.advance();
        checkLog(partial, "build/tests-partial.log", "[OK] weapons");
        partial.interrupt();
        checkLog(partial, "build/tests-partial.log", "Прервано  1/18");
        auto blocked = startTests("data/weapons.txt");
        blocked.beginLog("build/tests.log/blocked.log");
        blocked.advance();
        if (!blocked.saveFailed() || blocked.log().find("[OK] weapons") == std::string::npos)
            throw std::runtime_error("Потерян журнал при ошибке записи");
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
