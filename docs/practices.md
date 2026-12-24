# ОППО. Как устроен проект

Проект частично охватывает разделы 2.1.1–2.1.5 ФОС. Все примеры взяты из механики «Дрейфа». Материалы предназначены для демонстрации проекта на защите.

## 1. Объект из строки

Класс данных `Weapon` хранит имя, число снарядов, урон и интервал. В игре `Game::fire` использует эти поля для расчёта залпа и времени перезарядки. Первую реализацию можно открыть командой `git show practice-1:src/arsenal.cpp`.

| Строка или условие | Ожидаемый результат | Проверка |
|---|---|---|
| `weapon "Луч 2"  1 1 0.05` | Имя с пробелом, один снаряд, интервал 0,05 с | Пройдена |
| `weapon "Веер" 9 100 5` | Допустимы все верхние границы | Пройдена |
| Пустые строки между записями | Порядок и число орудий сохраняются | Пройдена |
| Неверный тип, пропущенная кавычка, пустое имя | Отказ с номером строки | Пройдена |
| Повтор имени, лишнее поле, выход за границы | Отказ с номером строки | Пройдена |
| `weapon "A" 1 1.5` | Ошибка целочисленного урона | Пройдена после исправления |

## 2. Декомпозиция и Git

Сравнить этапы можно командой `git diff practice-1 practice-2 -- src/arsenal.cpp`. Сначала цикл чтения содержал также разбор и печать. После рефакторинга остались три функции длиной до десяти строк. `main` управляет потоком ввода, `parseWeapon` возвращает объект, `printWeapon` выводит поля. Вывод для четырёх штатных орудий до и после рефакторинга совпал при проверке через diff. Стиль кода задан в `.clang-format` на основе LLVM.

## 3. Классы, ошибки и тесты

В `practice-3` разбор одной строки перенесён в [WeaponParser](../src/weapon.cpp). Класс Arsenal читает поток, следит за уникальностью имён и добавляет номер строки к диагностике. Функция загрузки в [main.cpp](../src/main.cpp) решает, как восстановиться после ошибки. Консольная утилита возвращает код 1. Игровая модель не зависит от окна и ввода с диска.

```mermaid
classDiagram
    class Weapon {
        +string name
        +int shots
        +int damage
        +float cooldown
    }
    class WeaponParser {
        +parse(line) Weapon
    }
    class Arsenal {
        +read(source) vector~Weapon~
    }
    Arsenal ..> WeaponParser : проверяет строки
    WeaponParser ..> Weapon : создаёт
    class Game {
        +tick(controls)
        +choose(index)
        +gun() Weapon
        -checkLevel()
    }
    class View {
        +draw(game, screen, pointer, warning)
    }
    Game "1" *-- "1..*" Weapon
    Game "1" *-- "1" Ship
    Game "1" *-- "9..*" Sector
    Sector "1" *-- "0..*" Rock
    Game "1" *-- "0..*" Enemy
    Game "1" *-- "0..*" Shot
    Game ..> Controls
    View ..> Game : читает
```

[Тесты парсера](../tests/weapon_test.cpp) работают с потоками в памяти. [Тесты симуляции](../tests/game_test.cpp) используют фиксированные начальные значения генератора. Они проверяют раскалывание, перенос XP, выдачу модулей, смену оружия, ремонт, выстрел врага, неуязвимость, смерть и новый забег. В нагрузочном сценарии восемь стартовых состояний проходят до 5000 шагов каждое или до гибели корабля.

## 4. Требования

[Роли, прецеденты и переходы между экранами](requirements.md) зафиксированы в `practice-4`. Снимки работающей игры дополняют первоначальные эскизы.

## 5. Анализ и исправления

Исходный модуль — `git show practice-3:src/weapon.cpp`. Изменения — `git diff practice-3 practice-5 -- src tests`. Среда замеров — Apple M2, macOS, Apple Clang 17.

**Статический анализ.** Clang Static Analyzer не выдал диагностик для исходного парсера и итоговых файлов C++. Команда для финальной версии с raylib из Homebrew приведена ниже.

```sh
clang++ --analyze -std=c++17 -Isrc -I/opt/homebrew/include -DDRIFT_DATA_DIR='"data"' \
  -Xanalyzer -analyzer-output=text src/*.cpp tests/*.cpp
```

**Динамический анализ.** В исходной версии запущены тесты парсера с AddressSanitizer и UndefinedBehaviorSanitizer. В итоговой версии обе группы CTest прошли с этими инструментами без сообщений. Проверялась модель без графического драйвера.

```sh
cmake -S . -B build-san -DBUILD_GAME=OFF -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake --build build-san --parallel
ctest --test-dir build-san --output-on-failure
```

**Обнаруженный дефект.** Ручная проверка граничного ввода `weapon "A" 1 1.5` показала, что оператор извлечения прочитал урон 1, а остаток .5 стал интервалом. Такая запись прошла с пропущенным полем. Теперь `readNumber` проверяет разделитель, читает целый токен и через `std::from_chars` проверяет, что в нём не осталось необработанных символов. Случай добавлен в тесты вместе с `1+2`. Проверка игрового боя также выявила потерю направления единичной длины. Теперь прицел меняется при любом ненулевом векторе.

**Профилирование.** Профиль LLVM для 100 000 строк показал 100 000 вызовов parse, 200 000 вызовов readNumber для int и 100 000 для float. Отдельно измерено время разбора одной и той же строки 100 000 раз через steady_clock, пять запусков с оптимизацией -O2 без профилирования.

| Этап | Время пяти запусков, мс | Медиана, мс |
|---|---|---:|
| practice-3 | 95,08 / 61,88 / 61,87 / 62,27 / 62,65 | 62,27 |
| practice-5 | 80,92 / 53,67 / 53,02 / 53,55 / 53,39 | 53,55 |

Медиана уменьшилась примерно на 14%. Замер касается только разбора конфигурации. Игра читает её один раз при запуске.

```sh
git show practice-3:src/weapon.cpp > build/before.cpp
clang++ -O2 -std=c++17 -Isrc tests/profile.cpp build/before.cpp -o build/before
clang++ -O2 -std=c++17 -Isrc tests/profile.cpp src/weapon.cpp -o build/after
for n in 1 2 3 4 5; do ./build/before; ./build/after; done
clang++ -O1 -std=c++17 -Isrc -fprofile-instr-generate tests/profile.cpp src/weapon.cpp -o build/profile
LLVM_PROFILE_FILE=build/run.profraw ./build/profile
xcrun llvm-profdata merge build/run.profraw -o build/run.profdata
xcrun llvm-profdata show --all-functions --counts build/run.profdata
```

**Документация и графическая проверка.** Команда `doxygen Doxyfile` создаёт справочник `build/docs/html/index.html`. В проекте проверено с Doxygen 1.18.0. Для проверки интерфейса из корня проекта после сборки выполни команды ниже. Понадобится графическая сессия. Программа выводит кадры в каталог build и завершается после экрана итогов.

```sh
cmake --build build --target screens
./build/screens
```
