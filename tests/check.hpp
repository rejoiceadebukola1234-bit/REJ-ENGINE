#pragma once

#include <cmath>
#include <cstdio>

inline int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::printf("%s:%d failed: %s\n", __FILE__, __LINE__, #condition);  \
            ++failures;                                                         \
        }                                                                       \
    } while (0)

inline bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
