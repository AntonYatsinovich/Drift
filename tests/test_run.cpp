#include "suite.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
std::string timestamp(const char *format) {
    auto now = std::time(nullptr);
    std::ostringstream result;
    result << std::put_time(std::localtime(&now), format);
    return result.str();
}
} // namespace

void TestRun::append(const std::string &line) {
    text += line + '\n';
    if (file.is_open() && !failed) {
        file << line << std::endl;
        failed = !file;
    }
}

void TestRun::beginLog(const std::filesystem::path &path) {
    failed = path.empty();
    if (!path.empty()) {
        std::error_code error;
        if (!path.parent_path().empty())
            std::filesystem::create_directories(path.parent_path(), error);
        if (!error)
            file.open(path);
        failed = !file.is_open();
    }
    header();
}

void TestRun::header() {
    append(timestamp("%Y-%m-%d %H:%M:%S") + "  Дрейф / запуск тестов  " + std::to_string(cases.size()));
}

void TestRun::advance() {
    if (!running())
        return;
    if (text.empty())
        header();
    auto &test = cases[done];
    test.time = timestamp("%H:%M:%S");
    const auto start = std::chrono::steady_clock::now();
    try {
        test.run();
        ++passed;
    } catch (const std::exception &error) {
        test.error = *error.what() ? error.what() : "Ошибка без описания";
    } catch (...) {
        test.error = "Неизвестная ошибка";
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::ostringstream duration;
    duration << std::fixed << std::setprecision(3)
             << std::chrono::duration<double, std::milli>(elapsed).count() << " мс";
    test.duration = duration.str();
    if (!test.error.empty() && passed == done)
        selected = done;
    ++done;
    append(test.time + (test.error.empty() ? "  [OK] " : "  [FAIL] ") + test.id +
           "  " + test.title + "  " + test.duration);
    append(std::string("    ") + test.description);
    if (!test.error.empty())
        append("    Причина: " + test.error);
    if (!running())
        finish();
}

void TestRun::finish() {
    append(timestamp("%H:%M:%S") + (running() ? "  Прервано" : "  Завершено") +
           "  " + std::to_string(done) + "/" + std::to_string(cases.size()) +
           "  Успешно " + std::to_string(passed) + "  Ошибок " + std::to_string(done - passed));
    if (file.is_open()) {
        file.close();
        failed = !file;
    }
}

void TestRun::interrupt() {
    if (running() && !text.empty())
        finish();
}
