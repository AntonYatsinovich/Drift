#pragma once

#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

struct TestCase {
    const char *id;
    const char *title;
    const char *description;
    std::function<void()> run;
    std::string error{}, time{}, duration{};
};

// Состояние одного запуска. Мир игрока и генератор случайных чисел не используются.
struct TestRun {
    std::vector<TestCase> cases;
    size_t done = 0, passed = 0, selected = 0;
    bool running() const { return done < cases.size(); }
    void beginLog(const std::filesystem::path &path);
    void advance();
    void interrupt();
    const std::string &log() const { return text; }
    bool saveFailed() const { return failed; }

  private:
    std::string text;
    std::ofstream file;
    bool failed = false;
    void header();
    void append(const std::string &line);
    void finish();
};

TestRun startTests(const std::filesystem::path &weapons);
void addCliTests(std::vector<TestCase> &cases, const std::filesystem::path &weapons);
void checkWeapons();
void checkSimulation();
void checkWaves();
