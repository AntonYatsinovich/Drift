#pragma once

#include "game.hpp"
#include "suite.hpp"
#include <raylib.h>

constexpr Vec center{640, 360};
constexpr Rectangle launchButton{88, 445, 354, 62};
constexpr Rectangle testButton{88, 518, 354, 53};
constexpr Rectangle retryButton{854, 48, 188, 46};
constexpr Rectangle menuButton{1056, 48, 154, 46};
constexpr Rectangle testRow(size_t i) {
    return {70.f + (i / 9) * 584, 164.f + (i % 9) * 46, 556, 42};
}
constexpr Rectangle card(int i) { return {154.f + i * 334, 255, 304, 230}; }

enum class Screen { Menu, Playing, Paused, Upgrade, Results, Tests };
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
    void draw(const Game &game, Screen screen, Vec pointer, const std::string &warning,
              const TestRun &tests) const;

  private:
    Font font{};
    void label(const std::string &text, float x, float y, float size, Color color = WHITE,
               float align = 0, float spacing = 1, float maxWidth = 1280) const;
    void menu(Vec pointer, const std::string &warning) const;
    void outlineButton(Rectangle rect, Vec pointer, const char *name, const char *key) const;
    void testScreen(Vec pointer, const TestRun &tests) const;
    void world(const Game &game) const;
    void hud(const Game &game) const;
    void overlay(const Game &game, Screen screen, Vec pointer) const;
};
