#include "check.hpp"
#include "suite.hpp"
#include "game.hpp"
#include "weapon.hpp"

#include <iostream>
#include <sstream>

namespace {
std::vector<Weapon> load(const std::string &text) {
    std::istringstream input(text);
    return Arsenal::read(input);
}

void reject(const std::string &text, const std::string &reason) {
    try {
        load(text);
    } catch (const std::invalid_argument &error) {
        if (std::string(error.what()).find(reason) != std::string::npos)
            return;
        throw std::runtime_error(text + " -> " + error.what() + ", ожидалось " + reason);
    }
    throw std::runtime_error("Ошибочно принято: " + text);
}

void valid() {
    const auto guns = load("  weapon   \"Пульс  2\"   1  1  0.05 \r\n\n"
                           "weapon\t\"Щит\"\t9\t100\t5\r\nweapon \"A\\\"B\" 3 10 5e-1");
    CHECK(guns.size() == 3);
    CHECK(guns[0].name == "Пульс  2" && guns[0].cooldown == .05f);
    CHECK(guns[1].name == "Щит" && guns[1].shots == 9 && guns[1].damage == 100);
    CHECK(guns[2].name == "A\"B" && guns[2].cooldown == .5f);
    std::string name(36, 'X');
    CHECK(load("weapon \"" + name + "\" 1 1 1").at(0).name == name);
}

// Декартово произведение двух целочисленных диапазонов и трёх значений интервала.
void grid() {
    WeaponParser parser;
    int count = 0;
    for (int shots = 1; shots <= 9; ++shots) {
        for (int damage = 1; damage <= 100; ++damage) {
            for (float delay : {.05f, .25f, 5.f}) {
                std::ostringstream text;
                text << "weapon \"Тест\" " << shots << "   " << damage << ' ' << delay;
                auto result = parser.parse(text.str());
                CHECK(result.name == "Тест" && result.shots == shots);
                CHECK(result.damage == damage && result.cooldown == delay);
                ++count;
            }
        }
    }
    CHECK(count == 2700);
    std::cout << "Проверено сочетаний: " << count << '\n';
}

void syntax() {
    reject("", "пустой арсенал");
    reject(" \t\r\n\n", "пустой арсенал");
    reject("laser \"A\" 1 1 1", "тип weapon");
    reject("weapon\"A\" 1 1 1", "тип weapon");
    reject("weapon", "кавычки");
    reject("weapon A 1 1 1", "кавычки");
    reject("weapon \"A 1 1 1", "кавычки");
    for (std::string name : {"", "  ", "A\tB", "A\rB"})
        reject("weapon \"" + name + "\" 1 1 1", "имя орудия");
    reject("weapon \"" + std::string(37, 'A') + "\" 1 1 1", "имя орудия");
    reject("weapon \"A\" 1 1 1 extra", "лишние данные");
    reject("weapon \"A\" 1 1 1\n \nweapon \"A\" 2 3 4", "строка 3: повтор имени");
    reject("weapon \"A\" 1 1 1\n\nweapon \"B\" 0 1 1", "строка 3: нужно от 1 до 9");
    try {
        WeaponParser{}.parse("");
        CHECK(false);
    } catch (const std::invalid_argument &e) {
        CHECK(std::string(e.what()).find("тип weapon") != std::string::npos);
    }
}

void numbers() {
    const std::string base = "weapon \"A\" ";
    for (auto fields : {"-1 1 1", "0 1 1", "10 1 1"})
        reject(base + fields, "от 1 до 9");
    for (auto fields : {"1 -1 1", "1 0 1", "1 101 1"})
        reject(base + fields, "урон");
    for (auto delay : {"0", "-1", "0.0499", "5.001", "nan", "inf", "-inf"})
        reject(base + "1 1 " + delay, "интервал");
    for (auto fields : {"1 1 1e500", "1 1 1e-500", "2 1 0,25", "2 1 0.2s", "X 1 1", "1 X 1",
                        "1 1 X", "1.5 2 1", "99999999999999999 1 1"})
        reject(base + fields, "некорректное число");
}

void separators() {
    for (auto suffix : {"1 1 1", "", "  ", " 1", " 1 1", " 1 1  "})
        reject(std::string("weapon \"A\"") + suffix, "разделяться пробелами");
    const std::string base = "weapon \"A\" ";
    for (auto fields : {"1 1.5", "1+2 0.3", "1 2+0.3", "1 1.25 2"})
        reject(base + fields, "некорректное число");
}

void streamFailure() {
    std::istringstream stream("weapon \"A\" 1 1 1");
    stream.setstate(std::ios::badbit);
    try {
        Arsenal::read(stream);
        CHECK(false);
    } catch (const std::runtime_error &e) {
        CHECK(std::string(e.what()) == "ошибка чтения");
    }
}

void configToBattle() {
    auto guns = load("weapon \"Луч\" 1 7 0.5\nweapon \"Пара\" 2 3 0.25");
    Game g(guns, 31);
    g.enemies.clear();
    for (auto &item : g.sectors)
        item.second.rocks.clear();
    Controls fire{{}, {1, 0}, true};
    g.tick(fire);
    CHECK(g.shots.size() == 1 && g.shots[0].damage == 7);
    CHECK(g.ship.reload == .5f);
    for (int i = 0; i < 58; ++i)
        g.tick(fire);
    CHECK(g.shots.size() == 1);
    g.ship.xp = g.ship.threshold();
    g.tick({});
    CHECK(g.mode == Mode::Upgrade && g.offers[0] == Module::Weapon);
    g.choose(0);
    g.shots.clear();
    for (int i = 0; i < 4; ++i)
        g.tick({});
    g.tick(fire);
    CHECK(g.gun().name == "Пара" && g.shots.size() == 2);
    CHECK(g.shots[0].damage == 3 && g.shots[1].damage == 3);
    CHECK(g.shots[0].velocity.y < 0 && g.shots[1].velocity.y > 0);
    CHECK(g.ship.reload == .25f);
}

void carry() {
    auto g = Game(load("weapon \"A\" 1 1 1"), 42);
    g.ship.xp = 18 + 30 + 7;
    g.tick({});
    CHECK(g.ship.level == 2 && g.ship.xp == 37);
    for (auto module : g.offers)
        CHECK(module != Module::Weapon);
    g.choose(1);
    CHECK(g.mode == Mode::Upgrade && g.ship.level == 3 && g.ship.xp == 7);
    g.choose(2);
    CHECK(g.mode == Mode::Flight && g.ship.unlocked == 1);
    try {
        Game empty({}, 42);
        CHECK(false);
    } catch (const std::invalid_argument &e) {
        CHECK(std::string(e.what()) == "Пустой арсенал");
    }
}

void limits() {
    Game g({{"A", 1, 1, 1}}, 17);
    g.ship.speed = 485;
    g.ship.fireRate = 3;
    g.ship.xp = g.ship.threshold();
    auto &rocks = g.sectors.at({0, 0}).rocks;
    rocks = {{{0, 724}, {0, -20}, 16, 0, 0, 1}};
    g.tick({{}, {0, -1}, false, true});
    CHECK(g.ship.velocity.x == 0 && g.ship.velocity.y < 0);
    CHECK(rocks.at(0).velocity.y == -20);
    CHECK(g.mode == Mode::Upgrade);
    for (auto choice : g.offers)
        CHECK(choice == Module::Power || choice == Module::Salvage || choice == Module::Hull);
    CHECK(g.offers[0] != g.offers[1] && g.offers[1] != g.offers[2] && g.offers[0] != g.offers[2]);
}

void rewards() {
    using Type = EnemyType;
    const std::pair<Type, int> cases[] = {{Type::Hunter, 14}, {Type::Gunner, 18},
                                          {Type::Lancer, 22}, {Type::Sniper, 26},
                                          {Type::Bomber, 32}, {Type::Flagship, 110}};
    for (auto [type, xp] : cases) {
        Game g({{"A", 1, 1, 1}}, 34);
        g.wave = type == Type::Flagship ? 5 : 4;
        g.ship.level = 12;
        g.ship.xpBonus = 2;
        g.enemies = {{{90, 0}, type, 1}};
        g.shots = {{{90, 0}, {}, 1, false, 1}, {{90, 0}, {}, 1, false, 1}};
        g.tick({});
        CHECK(g.kills == 1 && g.ship.xp == xp + 2 && g.enemies.empty());
    }
}
} // namespace

TestRun startTests(const std::filesystem::path &weapons) {
    TestRun tests;
    tests.cases = {
        {"weapons", "Разбор оружия",
         "Проверяем названия, допустимые параметры оружия и сообщения об ошибках.",
         checkWeapons},
        {"simulation", "Полёт и новый забег",
         "Корабль получает опыт, ремонтируется и начинает заново после гибели.",
         checkSimulation},
        {"waves", "Волны и флагман",
         "Проверяем смену волн, уклонение и обе фазы атаки флагмана.",
         checkWaves},
        {"defense.valid", "Корректные записи",
         "Пробелы внутри имени сохраняются. Допустимые границы приняты.",
         valid},
        {"defense.grid", "2700 комбинаций",
         "9 размеров залпа x 100 значений урона x 3 интервала стрельбы.",
         grid},
        {"defense.syntax", "Ошибки синтаксиса",
         "Неверный тип, повторы имён и лишние поля должны вызывать ошибку.",
         syntax},
        {"defense.numbers", "Границы чисел",
         "Отбрасываем дробный урон, переполнение и значения вне границ.",
         numbers},
        {"defense.separators", "Разделители полей",
         "Поле 1.5 нельзя принять за два отдельных числа 1 и 0.5.",
         separators},
        {"defense.stream", "Сбой чтения",
         "Повреждённый поток должен вызвать ошибку чтения.",
         streamFailure},
        {"defense.battle", "Оружие в бою",
         "Проверяем переход от одного снаряда с уроном 7 к двум с уроном 3.",
         configToBattle},
        {"defense.carry", "Перенос опыта",
         "55 XP дают два повышения подряд. На третьем уровне остаётся 7 XP.",
         carry},
        {"defense.limits", "Пределы улучшений",
         "На пределе скорости и темпа доступны три разных улучшения.",
         limits},
        {"defense.rewards", "Награды за врагов",
         "Два попадания в одну цель за шаг дают одну награду. Проверены 6 типов врагов.",
         rewards},
    };
    addCliTests(tests.cases, weapons);
    return tests;
}

void TestRun::advance() {
    if (!running())
        return;
    auto &test = cases[done];
    try {
        test.run();
        ++passed;
    } catch (const std::exception &error) {
        test.error = error.what();
    } catch (...) {
        test.error = "Неизвестная ошибка";
    }
    if (!test.error.empty() && passed == done)
        selected = done;
    ++done;
}
