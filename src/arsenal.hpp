#pragma once

#include <filesystem>
#include <iosfwd>

// Общая точка входа для утилиты и встроенных проверок. Пустой путь означает stdin.
int runArsenal(const std::filesystem::path &path, std::istream &input, std::ostream &out,
               std::ostream &err);
