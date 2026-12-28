#include "suite.hpp"
#include "arsenal.hpp"
#include <sstream>
#include <stdexcept>

namespace {
void verify(const std::filesystem::path &file, const std::string &text, int expectedCode,
            const std::string &expectedOut, const std::string &expectedError = "") {
    std::istringstream input(text);
    std::ostringstream out, err;
    const int code = runArsenal(file, input, out, err);
    if (code != expectedCode || err.str() != expectedError)
        throw std::runtime_error("Код " + std::to_string(code) + " / " + err.str());
    if (out.str() != expectedOut)
        throw std::runtime_error("Вывод отличается от эталона. Проверьте содержимое файла.");
}
constexpr auto sample = "Луч 2 | 3 x 2 | 0.25 с\n";
} // namespace

void addCliTests(std::vector<TestCase> &cases, const std::filesystem::path &weapons) {
    cases.push_back({"cli.stdin", "Ввод из потока",
                     "Из потока читается орудие Луч 2. Сверяем вывод, код и отсутствие ошибок.",
                     [] {
        verify({}, "weapon \"Луч 2\" 3 2 0.25\n", 0, sample);
    }});
    cases.push_back({"cli.file", "Ввод из файла",
                     "Файл с одним орудием даёт тот же результат, что и ввод из потока.",
                     [weapons] {
        verify(weapons.parent_path() / "test-weapon.txt", "", 0, sample);
    }});
    cases.push_back({"cli.invalid", "Ошибка в третьей строке",
                     "Ошибка числа в третьей строке отменяет вывод всего набора.",
                     [] {
        verify({}, "weapon \"A\" 1 1 1\n\nweapon \"B\" 1 1.5\n", 1, "",
               "Ошибка: строка 3: некорректное число: 1.5\n");
    }});
    cases.push_back({"cli.missing", "Недоступный файл",
                     "Отсутствующий файл должен вернуть код 1 и понятное сообщение.",
                     [weapons] {
        verify(weapons / "missing.txt", "", 1, "", "Ошибка: не удалось открыть файл\n");
    }});
    cases.push_back({"cli.default", "Штатный арсенал",
                     "Сверяем имена, порядок и параметры четырёх штатных орудий.",
                     [weapons] {
        verify(weapons, "", 0, "Импульс | 1 x 1 | 0.18 с\nВеер | 3 x 1 | 0.32 с\n"
                               "Копьё | 1 x 5 | 0.56 с\nШторм | 5 x 1 | 0.43 с\n");
    }});
}
