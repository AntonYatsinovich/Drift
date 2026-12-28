#pragma once

#include "game.hpp"
#include "suite.hpp"
#include "settings.hpp"
#include <raylib.h>

constexpr Vec center{640, 360};
constexpr Rectangle launchButton{88, 445, 354, 62};
constexpr Rectangle testButton{88, 518, 154, 53};
constexpr Rectangle settingsButton{254, 518, 188, 53};
constexpr Rectangle pauseButton(int i) { return {427, 299.f + i * 70, 426, 56}; }
constexpr Rectangle acceptButton{364, 404, 260, 56};
constexpr Rectangle cancelButton{656, 404, 260, 56};
constexpr Rectangle optionRow(int i) {
    return {i < 5 ? 66.f : 660.f, 178.f + (i % 5) * 70, 554, 60};
}
constexpr Rectangle resetButton{66, 606, 293, 56};
constexpr Rectangle discardButton{661, 606, 245, 56};
constexpr Rectangle applyButton{919, 606, 295, 56};
constexpr Rectangle copyButton{574, 48, 266, 46};
constexpr Rectangle retryButton{854, 48, 188, 46};
constexpr Rectangle menuButton{1056, 48, 154, 46};
constexpr Rectangle testRow(size_t i) {
    return {70.f, 176.f + i * 24, 1140, 24};
}
constexpr Rectangle card(int i) { return {154.f + i * 334, 255, 304, 230}; }

enum class Screen { Menu, Playing, Paused, Upgrade, Results, Tests, Settings, ConfirmMenu, ConfirmExit };

struct OptionsPanel {
    Settings active, draft;
    std::vector<std::string> weaponNames;
    int selected = 0;
    bool fromPause = false, saveFailed = false;
};
Camera2D viewport();
Vec cursor();
bool inside(Vec point, Rectangle rect);

/// Рисует экран в координатах 1280 × 720, независимо от размеров окна.
class View {
  public:
    View();
    ~View();
    View(const View &) = delete;
    View &operator=(const View &) = delete;
    void copyLog(const TestRun &tests);
    void draw(const Game &game, Screen screen, Vec pointer, const std::string &warning,
              const TestRun &tests, const OptionsPanel &options = {}) const;

  private:
    Font font{};
    double copiedUntil = 0;
    void label(const std::string &text, float x, float y, float size, Color color = WHITE,
               float align = 0, float spacing = 1, float maxWidth = 1280) const;
    void menu(Vec pointer, const std::string &warning) const;
    void outlineButton(Rectangle rect, Vec pointer, const char *name, const char *key) const;
    void testScreen(Vec pointer, const TestRun &tests) const;
    void settingsScreen(const OptionsPanel &options, Vec pointer) const;
    void pauseScreen(const Game &game, Screen screen, Vec pointer) const;
    void world(const Game &game) const;
    void hud(const Game &game, bool showRadar) const;
    void overlay(const Game &game, Screen screen, Vec pointer) const;
};
