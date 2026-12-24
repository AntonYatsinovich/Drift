#pragma once

#include <stdexcept>
#include <string>

inline void check(bool result, const char *expression, int line) {
    if (!result)
        throw std::runtime_error("Проверка не прошла, строка " + std::to_string(line) + ": " +
                                 expression);
}

#define CHECK(expression) check((expression), #expression, __LINE__)
