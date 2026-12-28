#include "view.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
std::filesystem::path weaponPath() {
    namespace fs = std::filesystem;
    auto path = fs::path(DRIFT_DATA_DIR) / "weapons.txt";
    if (!fs::exists(path))
        path = fs::path(GetApplicationDirectory()) / "data" / "weapons.txt";
    return path;
}

std::vector<Weapon> loadWeapons(const std::filesystem::path &path, std::string &warning) {
    try {
        std::ifstream input(path);
        if (!input)
            throw std::runtime_error("нет файла weapons.txt");
        return Arsenal::read(input);
    } catch (const std::exception &e) {
        warning = "Запасной арсенал / " + std::string(e.what());
        std::cerr << warning << '\n';
        std::istringstream defaults("weapon \"Импульс\" 1 1 0.18\nweapon \"Веер\" 3 1 0.32");
        return Arsenal::read(defaults);
    }
}

Controls input(Vec pointer) {
    Vec move{float(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
             float(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
    return {move, pointer - center, IsMouseButtonDown(MOUSE_BUTTON_LEFT), IsKeyPressed(KEY_SPACE),
            IsKeyPressed(KEY_Q) || GetMouseWheelMove() != 0};
}

void run() {
    View view;
    std::string warning;
    const auto path = weaponPath();
    auto weapons = loadWeapons(path, warning);
    TestRun tests;
    Game game(weapons, 0);
    Screen screen = Screen::Menu;
    float accumulator = 0;
    Controls pending{};
    while (!WindowShouldClose()) {
        const auto pointer = cursor();
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool enter = IsKeyPressed(KEY_ENTER);
        const bool back = IsKeyPressed(KEY_ESCAPE);
        if (screen == Screen::Menu && back)
            break;
        if (screen == Screen::Menu && (IsKeyPressed(KEY_T) || (click && inside(pointer, testButton)))) {
            tests = startTests(path);
            screen = Screen::Tests;
        } else if (screen == Screen::Tests) {
            if (back || (click && inside(pointer, menuButton))) {
                screen = Screen::Menu;
            } else if (IsKeyPressed(KEY_R) || (click && inside(pointer, retryButton))) {
                tests = startTests(path);
            } else {
                if (click)
                    for (size_t i = 0; i < tests.cases.size(); ++i)
                        if (inside(pointer, testRow(i)))
                            tests.selected = i;
                tests.advance();
            }
        } else if ((screen == Screen::Menu || screen == Screen::Results) &&
            (enter || (screen == Screen::Menu && click && inside(pointer, launchButton)))) {
            game = Game(weapons, std::random_device{}());
            accumulator = 0;
            pending = {};
            screen = Screen::Playing;
        } else if (screen == Screen::Results && back) {
            screen = Screen::Menu;
        } else if (screen == Screen::Paused && back) {
            screen = Screen::Playing;
        } else if (screen == Screen::Upgrade) {
            for (int i = 0; i < 3; ++i) {
                if (IsKeyPressed(KEY_ONE + i) || (click && inside(pointer, card(i)))) {
                    game.choose(i);
                    if (game.mode == Mode::Flight)
                        screen = Screen::Playing;
                    break;
                }
            }
        } else if (screen == Screen::Playing) {
            if (back || !IsWindowFocused()) {
                screen = Screen::Paused;
            } else {
                Controls current = input(pointer);
                current.dash |= pending.dash;
                current.cycle |= pending.cycle;
                pending = current;
                accumulator += std::min(GetFrameTime(), .1f);
                while (accumulator >= step && game.mode == Mode::Flight) {
                    game.tick(pending);
                    pending.dash = pending.cycle = false;
                    accumulator -= step;
                }
                if (game.mode == Mode::Upgrade)
                    screen = Screen::Upgrade;
                if (game.mode == Mode::Dead)
                    screen = Screen::Results;
            }
        }
        if (screen == Screen::Playing && !IsCursorHidden())
            HideCursor();
        if (screen != Screen::Playing && IsCursorHidden())
            ShowCursor();
        view.draw(game, screen, pointer, warning, tests);
    }
}
} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Дрейф");
    SetWindowMinSize(800, 450);
    SetExitKey(KEY_NULL);
    SetTargetFPS(120);
    run();
    CloseWindow();
}
