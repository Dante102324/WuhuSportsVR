#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>

extern int g_test_failures;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition \
                      << "\n";                                                        \
            ++g_test_failures;                                                        \
        }                                                                             \
    } while (false)

#define CHECK_NEAR(actual, expected, epsilon)                                         \
    do {                                                                              \
        const double check_actual = static_cast<double>(actual);                      \
        const double check_expected = static_cast<double>(expected);                  \
        if (std::fabs(check_actual - check_expected) > (epsilon)) {                   \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_NEAR failed: "       \
                      << #actual << " = " << check_actual << ", expected "            \
                      << check_expected << "\n";                                      \
            ++g_test_failures;                                                        \
        }                                                                             \
    } while (false)
