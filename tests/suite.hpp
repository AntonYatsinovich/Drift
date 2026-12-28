#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

struct TestCase {
    const char *id;
    const char *title;
    const char *description;
    std::function<void()> run;
    std::string error{};
};

// Состояние одного запуска. Мир игрока и генератор случайных чисел не используются.
struct TestRun {
    std::vector<TestCase> cases;
    size_t done = 0, passed = 0, selected = 0;
    bool running() const { return done < cases.size(); }
    void advance();
};

TestRun startTests(const std::filesystem::path &weapons);
void addCliTests(std::vector<TestCase> &cases, const std::filesystem::path &weapons);
void checkWeapons();
void checkSimulation();
void checkWaves();
