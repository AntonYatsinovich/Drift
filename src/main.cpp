#include "view.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
std::filesystem::path weaponPath() {
    namespace fs = std::filesystem;
#ifdef DRIFT_DATA_DIR
    auto path = fs::path(DRIFT_DATA_DIR) / "weapons.txt";
    if (fs::exists(path))
        return path;
#endif
    fs::path base(GetApplicationDirectory());
#ifdef __APPLE__
    base = base / ".." / "Resources";
#endif
    return base / "data" / "weapons.txt";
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

void applyDisplay(const Settings &settings) {
    SetTargetFPS(settings.fps);
    if (bool(settings.fullscreen) != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
        ToggleBorderlessWindowed();
}

void editSettings(OptionsPanel &options, Screen &screen, Vec pointer, bool click) {
    const auto back = options.fromPause ? Screen::Paused : Screen::Menu;
    auto pressed = [&](int key, Rectangle area) {
        return IsKeyPressed(key) || (click && inside(pointer, area));
    };
    if (pressed(KEY_ESCAPE, discardButton)) {
        screen = back;
    } else if (pressed(KEY_ENTER, applyButton)) {
        options.active = options.draft;
        applyDisplay(options.active);
        options.saveFailed = !saveSettings(options.active, settingsPath());
        screen = back;
    } else if (pressed(KEY_R, resetButton)) {
        options.draft = {};
    } else {
        const int rows = 9;
        int vertical = IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP);
        options.selected = (options.selected + rows + vertical) % rows;
        int direction = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT);
        for (int i = 0; i < rows; ++i) {
            auto rect = optionRow(i);
            if (click && inside(pointer, rect)) {
                options.selected = i;
                direction = pointer.x < rect.x + rect.width - 210 ? -1 : 1;
            }
        }
        if (direction)
            options.draft.change(options.selected, direction, int(options.weaponNames.size()));
    }
}

void run() {
    View view;
    std::string warning;
    const auto path = weaponPath();
    auto weapons = loadWeapons(path, warning);
    OptionsPanel options;
    std::ifstream config(settingsPath());
    options.active = Settings::read(config);
    config.close();
    if (size_t(options.active.firstWeapon) >= weapons.size())
        options.active.firstWeapon = 0;
    for (const auto &gun : weapons)
        options.weaponNames.push_back(gun.name);
    applyDisplay(options.active);
    TestRun tests;
    double nextTest = 0;
    auto beginTests = [&] {
        tests = startTests(path);
        auto logPath = settingsPath();
        if (!logPath.empty())
            logPath.replace_filename("tests.log");
        tests.beginLog(logPath);
        nextTest = GetTime();
    };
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
        auto action = [&](int key, Rectangle button) {
            return IsKeyPressed(key) || (click && inside(pointer, button));
        };
        if ((screen == Screen::Menu && action(KEY_O, settingsButton)) ||
            (screen == Screen::Paused && action(KEY_O, pauseButton(1)))) {
            options.draft = options.active;
            options.fromPause = screen == Screen::Paused;
            options.selected = 0;
            screen = Screen::Settings;
        } else if (screen == Screen::Settings) {
            editSettings(options, screen, pointer, click);
        } else if (screen == Screen::Menu && action(KEY_T, testButton)) {
            beginTests();
            screen = Screen::Tests;
        } else if (screen == Screen::Tests) {
            if (action(KEY_ESCAPE, menuButton)) {
                tests.interrupt();
                screen = Screen::Menu;
            } else if (action(KEY_R, retryButton)) {
                tests.interrupt();
                beginTests();
            } else {
                if (action(KEY_C, copyButton))
                    view.copyLog(tests);
                if (click)
                    for (size_t i = 0; i < tests.cases.size(); ++i)
                        if (inside(pointer, testRow(i)))
                            tests.selected = i;
                if (tests.running() && GetTime() >= nextTest) {
                    tests.advance();
                    // Пауза между строками не входит во время выполнения теста.
                    nextTest = GetTime() + .10;
                }
            }
        } else if ((screen == Screen::Menu || screen == Screen::Results) &&
            (enter || (screen == Screen::Menu && click && inside(pointer, launchButton)))) {
            game = options.active.newGame(weapons, std::random_device{}());
            accumulator = 0;
            pending = {};
            screen = Screen::Playing;
        } else if (screen == Screen::Results && back) {
            screen = Screen::Menu;
        } else if (screen == Screen::Paused) {
            if (action(KEY_ESCAPE, pauseButton(0)) || enter)
                screen = Screen::Playing;
            else if (action(KEY_M, pauseButton(2)))
                screen = Screen::ConfirmMenu;
            else if (action(KEY_Q, pauseButton(3)))
                screen = Screen::ConfirmExit;
        } else if (screen == Screen::ConfirmMenu || screen == Screen::ConfirmExit) {
            if (action(KEY_ESCAPE, cancelButton))
                screen = Screen::Paused;
            else if (action(KEY_ENTER, acceptButton)) {
                if (screen == Screen::ConfirmExit)
                    break;
                screen = Screen::Menu;
            }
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
                current.fire |= bool(options.active.autoFire);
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
        view.draw(game, screen, pointer, warning, tests, options);
    }
    if (screen == Screen::Tests)
        tests.interrupt();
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
