#include "view.hpp"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace {
using std::string;
using std::to_string;
constexpr Color dim{147, 147, 147, 255};
constexpr Color soft{199, 199, 199, 255};
constexpr Color faint{72, 72, 72, 255};

Vector2 v(Vec p) { return {p.x, p.y}; }
void line(Vec a, Vec b, float width = 1.5f, Color ink = WHITE) {
    DrawLineEx(v(a), v(b), width, ink);
}
void plus(Vec p, float size, Color c, float width = 1.4f) {
    line(p - Vec{size, 0}, p + Vec{size, 0}, width, c);
    line(p - Vec{0, size}, p + Vec{0, size}, width, c);
}
void ring(Vec p, float radius, Color c, float width = 1.4f) {
    DrawRing(v(p), radius - width / 2, radius + width / 2, 0, 360, 64, c);
}
void path(Vec p, float angle, float scale, std::initializer_list<Vec> points, float thickness,
          Color c) {
    Vec x = direction(angle) * scale, y{-x.y, x.x};
    Vec last{};
    for (auto it = points.begin(); it != points.end(); ++it) {
        Vec next = p + x * it->x + y * it->y;
        if (it != points.begin())
            line(last, next, thickness, c);
        last = next;
    }
}

string clockText(float time) {
    char text[32];
    std::snprintf(text, sizeof(text), "%02d:%02d", int(time) / 60, int(time) % 60);
    return text;
}

void stars(Vec camera) {
    for (int i = 0; i < 220; ++i) {
        float speed = .13f + .09f * (i % 4);
        float x = std::fmod(i * 389.31f - camera.x * speed, 1280.f);
        float y = std::fmod(i * i * 17.17f - camera.y * speed, 720.f);
        Vec p{x < 0 ? x + 1280 : x, y < 0 ? y + 720 : y};
        if (i % 21 == 0)
            plus(p, 2.7f, dim, 1);
        else
            DrawCircleV(v(p), .6f + .24f * (i % 4), i % 3 ? faint : soft);
    }
}

void shipArt(Vec p, float angle, float scale, float thrust) {
    float w = scale > 1 ? 2.5f : 2;
    path(p, angle, scale,
         {{-13, -5}, {-5, -5}, {4, -8}, {21, 0}, {4, 8}, {-5, 5}, {-13, 5}, {-13, -5}}, w, WHITE);
    path(p, angle, scale, {{-6, -5}, {-17, -14}, {-6, -14}, {10, -5}}, w, WHITE);
    path(p, angle, scale, {{-6, 5}, {-17, 14}, {-6, 14}, {10, 5}}, w, WHITE);
    path(p, angle, scale, {{1, -3}, {9, 0}, {1, 3}, {1, -3}}, 1.4f, WHITE);
    if (thrust > 0) {
        path(p, angle, scale, {{-16, -3}, {-16 - thrust, 0}, {-16, 3}}, w, WHITE);
        for (float dy : {-10, 10})
            path(p, angle, scale, {{-18, dy}, {-22 - thrust * .72f, dy}}, 1.4f, soft);
    }
}

void rockArt(Vec p, float angle, float r, float flash) {
    Vec points[12];
    float weight = r > 80 ? 2.6f : 1.75f;
    for (int i = 0; i < 12; ++i) {
        float jitter = std::sin(r * 2.7f + i * 16.43f + i * i);
        points[i] = p + direction(angle + tau * i / 12) * (r * (.94f + .135f * jitter));
    }
    for (int i = 0; i < 12; ++i) {
        Vec b = points[(i + 1) % 12];
        DrawTriangle(v(p), v(b), v(points[i]), flash > 0 ? soft : BLACK);
        line(points[i], b, weight, soft);
    }
    if (r > 26) {
        Vec a = p + (points[2] - p) * .62f;
        line(points[1], a, 1.3f, dim);
        line(a, points[4], 1.3f, dim);
        line(points[7], p + (points[8] - p) * .72f, 1.3f, dim);
    }
    if (r > 80) {
        Vec a = p + (points[8] - p) * .72f;
        line(a, points[10], 1.5f, dim);
        line(a, p + (points[6] - p) * .46f, 1.5f, dim);
        for (int i = 1; i < 13; ++i) {
            float t = i / 14.f;
            line(points[1] * (1 - t) + points[2] * t,
                 points[1] * (1 - t) + points[2] * t + direction(angle + 4.4f) * (t * r * .27f), 1,
                 dim);
        }
    }
}

void enemyArt(Vec p, float a, bool gunner, float flash) {
    Color c = flash > 0 ? dim : WHITE;
    if (gunner) {
        DrawPolyLinesEx(v(p), 6, 17, a * 360 / tau, 2, c);
        ring(p, 8, c, 2);
        path(p, a, 1, {{10, -5}, {24, -5}, {24, 5}, {10, 5}}, 2, c);
        for (int i = 0; i < 3; i++) {
            Vec u = direction(a + tau * (i + .5f) / 3);
            line(p + u * 19, p + u * 24, 2, c);
        }
    } else {
        for (float side : {-1, 1})
            path(p, a, 1,
                 {{19, side * 13},
                  {-6, side * 17},
                  {-18, 0},
                  {-4, 0},
                  {3, side * 8},
                  {19, side * 13}},
                 2, c);
        DrawPoly(v(p + direction(a) * 4), 4, 5, a * 360 / tau, c);
    }
}

void stationArt(Vec p, bool used, float time) {
    Color c = used ? faint : WHITE;
    plus(p, 10, c, 4);
    DrawPolyLinesEx(v(p), 8, 24, 22.5f, 1.8f, c);
    if (!used)
        for (int i = 0; i < 4; i++) {
            float start = i * 90 + time * 25;
            DrawRing(v(p), 34, 35.6f, start, start + 52, 14, dim);
        }
}

void title() {
    // Собственный контурный логотип на сетке 8 x 10.
    auto stroke = [](int column, std::initializer_list<Vec> points) {
        Vec last{};
        for (auto it = points.begin(); it != points.end(); ++it) {
            Vec next{93 + column * 102 + it->x * 10 + (10 - it->y) * 1.6f, 211 + it->y * 10};
            if (it != points.begin())
                line(last, next, 8, WHITE);
            DrawCircleV(v(next), 4, WHITE);
            last = next;
        }
    };
    stroke(0, {{0, 10}, {0, 8}, {8, 8}, {8, 10}});
    stroke(0, {{1, 8}, {2, 5}, {2, 0}, {7, 0}, {7, 8}});
    stroke(1, {{1, 9}, {1, 0}, {6, 0}, {8, 2}, {8, 4}, {6, 5.5}, {1, 5.5}});
    stroke(2, {{8, 0}, {1, 0}, {1, 9}, {8, 9}});
    stroke(2, {{1, 4.5}, {6, 4.5}});
    stroke(3, {{1, 0}, {1, 9}, {8, 0}, {8, 9}});
    stroke(3, {{3, -2.5}, {4, -1.7}, {5, -1.7}, {6, -2.5}});
    stroke(4, {{4, 0}, {4, 9}});
    stroke(
        4,
        {{0, 3}, {1.5, 1.5}, {6.5, 1.5}, {8, 3}, {8, 6}, {6.5, 7.5}, {1.5, 7.5}, {0, 6}, {0, 3}});
}

void menuArt(float time) {
    float phase = .12f * std::sin(time * .48f);
    Vec rock{1020, 255 + phase * 60};
    rockArt(rock, phase + .8f, 136, 0);
    rockArt({770, 131}, -phase, 30, 0);
    rockArt({1155, 465}, phase * 2, 53, 0);
    rockArt({970, 496}, -phase, 17, 0);
    rockArt({815, 310}, -phase, 22, 0);
    Vec point{751, 473 + phase * 70};
    float a = (rock - point).angle();
    Vec u = direction(a);
    shipArt(point, a, 2.8f, 18 + std::sin(time * 10) * 3);
    for (int i = 0; i < 3; ++i) {
        float t = std::fmod(time * 190 + 48 * i, 144.f);
        line(point + u * (74 + t), point + u * (91 + t), 3.2f, WHITE);
    }
    for (int i = 0; i < 18; ++i) {
        float t = std::fmod(time * 1.25f + i * .41f, 1.f);
        Vec normal = direction(a + 1.6f + i * .19f);
        Vec start = point + u * 222 + normal * (t * 68);
        line(start, start + normal * (3 + 8 * t), 1.8f, Fade(WHITE, 1 - t));
    }
}
} // namespace

Camera2D viewport() {
    float scale = std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f);
    return {{GetScreenWidth() * .5f, GetScreenHeight() * .5f}, v(center), 0, scale};
}
Vec cursor() {
    auto p = GetScreenToWorld2D(GetMousePosition(), viewport());
    return {p.x, p.y};
}
bool inside(Vec point, Rectangle rect) { return CheckCollisionPointRec(v(point), rect); }

View::View() {
    std::vector<int> codes;
    for (int i = 32; i < 127; i++)
        codes.push_back(i);
    codes.push_back(0x401);
    codes.push_back(0x451);
    for (int i = 0x410; i <= 0x44f; i++)
        codes.push_back(i);
    for (auto file :
         {"/System/Library/Fonts/Supplemental/Andale Mono.ttf",
          "/System/Library/Fonts/Supplemental/Courier New Bold.ttf", "C:/Windows/Fonts/consola.ttf",
          "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
          "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
          "/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf"}) {
        if (!FileExists(file))
            continue;
        font = LoadFontEx(file, 54, codes.data(), int(codes.size()));
        if (font.texture.id != 0 && font.texture.id != GetFontDefault().texture.id) {
            GenTextureMipmaps(&font.texture);
            SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
            return;
        }
    }
    throw std::runtime_error("Установите моноширинный шрифт DejaVu Sans Mono");
}

View::~View() { UnloadFont(font); }

void View::label(const string &text, float x, float y, float size, Color color, float align,
                 float spacing, float maxWidth) const {
    float width = MeasureTextEx(font, text.c_str(), size, spacing).x;
    if (width > maxWidth) {
        size *= maxWidth / width;
        spacing *= maxWidth / width;
        width = maxWidth;
    }
    DrawTextEx(font, text.c_str(), {x - align * width, y}, size, spacing, color);
}

void View::menu(Vec pointer, const string &warning) const {
    float time = float(GetTime());
    stars({time * 8, time * 2});
    menuArt(time);
    title();
    label("ОРБИТАЛЬНЫЙ ПОЯС   /   01", 90, 115, 18, dim, 0, 3);
    label("Разбивай астероиды. Улучшай корабль.", 90, 354, 24, WHITE);
    label("Одна жизнь. Без сохранений.", 90, 390, 21, soft);
    bool hover = inside(pointer, launchButton);
    DrawRectangleRec(launchButton, hover ? soft : WHITE);
    label("НАЧАТЬ ПОЛЁТ", 110, 463, 24, BLACK, 0, 2);
    label("ENTER", 420, 466, 19, BLACK, 1);
    line({88, 595}, {1192, 595}, 1, faint);
    label("WASD   Движение", 90, 622, 20, soft);
    label("ЛКМ   Огонь", 362, 622, 20, soft);
    label("ПРОБЕЛ   Рывок", 594, 622, 20, soft);
    label("Q   Оружие", 850, 622, 20, soft);
    label("ESC   Пауза", 1190, 622, 20, soft, 1);
    if (!warning.empty())
        label(warning, 90, 666, 17, WHITE, 0, 1, 1100);
}

void View::world(const Game &game) const {
    const auto &ship = game.ship;
    auto project = [&](Vec p) { return p - ship.pos + center; };
    stars(ship.pos);
    for (auto id : game.nearby) {
        const auto &sector = game.sectors.at(id);
        for (const auto &rock : sector.rocks) {
            Vec p = project(rock.pos);
            if (p.x > -64 && p.y > -64 && p.x < 1344 && p.y < 784)
                rockArt(p, rock.angle, rock.radius, rock.flash);
        }
        stationArt(project(sector.station), sector.used, game.time);
    }
    for (const auto &enemy : game.enemies)
        enemyArt(project(enemy.pos), (ship.pos - enemy.pos).angle(), enemy.gunner, enemy.flash);
    for (const auto &shot : game.shots) {
        Vec p = project(shot.pos);
        if (shot.hostile) {
            ring(p, 6, WHITE, 2);
            DrawCircleV(v(p), 2, WHITE);
        } else
            line(p, p - shot.velocity.unit() * 14, shot.damage >= 5 ? 4 : 2.5f, WHITE);
    }
    for (const auto &spark : game.sparks) {
        Vec p = project(spark.pos);
        line(p, p + spark.velocity * .05f, 1.5f, Fade(WHITE, std::min(1.f, spark.life * 4)));
    }
    if (ship.hull > 0) {
        if (ship.invulnerable > 0)
            ring(center, 29, dim, 1.6f);
        if (ship.boost > 0)
            line(center, center - ship.velocity * .096f, 4, dim);
        shipArt(center, ship.aim.angle(), 1.18f, std::min(28.f, ship.velocity.length() * .04f));
    }
    for (const auto &popup : game.popups) {
        Vec p = project(popup.pos);
        label(popup.label, p.x, p.y - 59, 20, Fade(WHITE, std::min(1.f, popup.life * 3)), .5f);
    }
}

namespace {
void radar(const Game &game) {
    Vec p{1180, 623};
    DrawCircleV(v(p), 66, Fade(BLACK, .87f));
    ring(p, 66, dim, 1.2f);
    ring(p, 33, faint, 1);
    plus(p, 65, faint, 1);
    DrawCircleV(v(p), 3, WHITE);
    for (auto id : game.nearby) {
        const auto &sector = game.sectors.at(id);
        Vec d = sector.station - game.ship.pos;
        if (!sector.used && d.length() < 1300)
            plus(p + d * .05f, 4.5f, WHITE, 2);
    }
    for (auto &enemy : game.enemies) {
        Vec d = enemy.pos - game.ship.pos;
        if (d.length() < 1300)
            DrawPolyLinesEx(v(p + d * .05f), 4, 4, 0, 1.7f, WHITE);
    }
}

struct Description {
    string name, detail;
};
Description describe(Module module, const Game &g) {
    switch (module) {
    case Module::Weapon: {
        const auto &next = g.weapons[g.ship.unlocked];
        return {next.name, "Залп " + to_string(next.shots) + " x " +
                               to_string(next.damage + g.ship.damageBonus)};
    }
    case Module::Power:
        return {"Усилитель", "+1 к урону снаряда"};
    case Module::Hull:
        return {"Броня", "+1 корпус и ремонт"};
    case Module::Thruster:
        return {"Турбина", "+45 к скорости"};
    case Module::Rate:
        return {"Ускоритель", "+25% базового темпа"};
    case Module::Salvage:
        return {"Сканер", "+2 XP за цель"};
    }
    return {};
}

void icon(Module module, Vec p, Color c) {
    switch (module) {
    case Module::Weapon:
        for (float angle : {-.55f, 0.f, .55f})
            path(p + Vec{-19, 0}, angle, 1, {{0, 0}, {35, 0}, {28, -5}, {35, 0}, {28, 5}}, 2, c);
        break;
    case Module::Hull:
        path(p, 0, 1, {{0, 22}, {-16, 9}, {-16, -12}, {0, -18}, {16, -12}, {16, 9}, {0, 22}}, 2, c);
        plus(p, 8, c, 2);
        break;
    case Module::Power:
        path(p, 0, 1, {{5, -21}, {-15, 4}, {-2, 4}, {-5, 21}, {15, -5}, {3, -5}, {5, -21}}, 2, c);
        break;
    case Module::Thruster:
        for (float dx : {-18, -4, 10})
            path(p + Vec{dx, 0}, 0, 1, {{0, -14}, {12, 0}, {0, 14}}, 2, c);
        break;
    case Module::Rate:
        for (float dx : {-15, 0, 15})
            path(p + Vec{dx, 0}, 0, 1, {{-4, 17}, {-4, -10}, {0, -18}, {4, -10}, {4, 17}, {-4, 17}},
                 2, c);
        break;
    case Module::Salvage:
        ring(p, 19, c);
        ring(p, 11, c);
        plus(p, 24, c);
        break;
    }
}
} // namespace

void View::hud(const Game &game) const {
    const auto &s = game.ship;
    DrawRectangle(0, 0, 1280, 77, Fade(BLACK, .8f));
    label("КОРПУС", 34, 19, 18, soft, 0, 2);
    label(to_string(s.hull) + "/" + to_string(s.maxHull), 224, 19, 18, WHITE, 1);
    const int count = std::min(s.maxHull, 20);
    const float unit = 192.f / count;
    for (int i = 0; i < count; ++i)
        DrawRectangleRec({34 + i * unit, 47, unit - 3, 9},
                         i * s.maxHull < s.hull * count ? WHITE : faint);
    label("УР. " + to_string(s.level), 492, 19, 18, WHITE, 0, 2);
    label(to_string(s.xp) + " / " + to_string(s.threshold()) + " XP", 788, 19, 18, soft, 1);
    line({492, 51}, {788, 51}, 4, faint);
    line({492, 51}, {492 + 296.f * s.xp / s.threshold(), 51}, 4, WHITE);
    label(clockText(game.time), 1246, 15, 28, WHITE, 1, 2);
    auto [x, y] = game.cell();
    label("СЕКТОР " + to_string(x) + " / " + to_string(y), 1246, 46, 16, dim, 1);
    DrawRectangle(22, 598, 311, 108, Fade(BLACK, .74f));
    label(game.gun().name, 36, 607, 25, WHITE, 0, 1, 200);
    if (s.unlocked > 1)
        label("[Q] " + to_string(s.equipped + 1) + "/" + to_string(s.unlocked), 316, 611, 17, dim,
              1);
    label("РЫВОК", 36, 654, 18, soft, 0, 2);
    line({127, 664}, {316, 664}, 3, faint);
    line({127, 664}, {127 + 189 * (1 - s.dash / dashDelay), 664}, 3, WHITE);
    radar(game);
    if (game.time < 8) {
        DrawRectangle(501, 650, 278, 33, Fade(BLACK, .83f));
        label("+  Ремонт     <>  Враг", 640, 657, 18, soft, .5f);
    }
}

void View::overlay(const Game &game, Screen screen, Vec pointer) const {
    DrawRectangle(0, 0, 1280, 720, Fade(BLACK, .87f));
    const auto &s = game.ship;
    if (screen == Screen::Upgrade) {
        label("УРОВЕНЬ " + to_string(s.level), 640, 119, 24, soft, .5f, 4);
        label("ВЫБЕРИ МОДУЛЬ", 640, 164, 45, WHITE, .5f, 5);
        for (int i = 0; i < 3; i++) {
            auto box = card(i);
            bool hover = inside(pointer, box);
            Color c = hover ? BLACK : WHITE;
            DrawRectangleRec(box, hover ? WHITE : BLACK);
            DrawRectangleLinesEx(box, 1.6f, c);
            float x = box.x + box.width * .5f;
            auto module = game.offers[i];
            auto text = describe(module, game);
            label("0" + to_string(i + 1), box.x + 18, 270, 18, hover ? BLACK : dim);
            if (module == Module::Weapon)
                label("ОРУЖИЕ", box.x + box.width - 18, 270, 18, c, 1);
            icon(module, {x, 330}, c);
            label(text.name, x, 383, 27, c, .5f, 1, 267);
            label(text.detail, x, 427, 20, hover ? BLACK : soft, .5f, 1, 267);
        }
        label("1  /  2  /  3    или клик мышью", 640, 549, 20, soft, .5f);
        return;
    }
    bool dead = screen == Screen::Results;
    label(dead ? "КОРАБЛЬ ПОТЕРЯН" : "ПАУЗА", 640, 181, 49, WHITE, .5f, 5);
    label(clockText(game.time) + "    /    УРОВЕНЬ " + to_string(s.level), 640, 260, 23, soft, .5f,
          2);
    line({369, 319}, {911, 319}, 1, faint);
    label("Астероиды  " + to_string(game.mined), 380, 352, 22);
    label("Враги  " + to_string(game.kills), 900, 352, 22, WHITE, 1);
    label(game.gun().name, 380, 404, 21, soft, 0, 1, 240);
    label("Урон  " + to_string(game.gun().shots) + " x " +
              to_string(game.gun().damage + s.damageBonus),
          900, 404, 21, soft, 1);
    line({369, 465}, {911, 465}, 1, faint);
    label(dead ? "ENTER   Новый полёт      ESC   Меню" : "ESC   Продолжить", 640, 515, 23, WHITE,
          .5f);
}

void View::draw(const Game &game, Screen screen, Vec pointer, const string &warning) const {
    BeginDrawing();
    ClearBackground(BLACK);
    auto camera = viewport();
    BeginScissorMode(int(camera.offset.x - 640 * camera.zoom),
                     int(camera.offset.y - 360 * camera.zoom), int(1280 * camera.zoom),
                     int(720 * camera.zoom));
    BeginMode2D(camera);
    if (screen == Screen::Menu)
        menu(pointer, warning);
    else {
        world(game);
        if (screen == Screen::Playing) {
            hud(game);
            ring(pointer, 9, WHITE, 1.4f);
            plus(pointer, 4, WHITE);
        } else
            overlay(game, screen, pointer);
    }
    EndMode2D();
    EndScissorMode();
    EndDrawing();
}
