// Minimales Test-Hilfsmittel (keine externe Abhängigkeit)
#pragma once

#include <cstdio>
#include <string>

namespace minitest {
inline int &fehler() { static int n = 0; return n; }
inline int &pruefungen() { static int n = 0; return n; }
}

#define CHECK(bedingung)                                                                  \
    do {                                                                                  \
        ++minitest::pruefungen();                                                         \
        if (!(bedingung)) {                                                               \
            ++minitest::fehler();                                                         \
            std::fprintf(stderr, "%s:%d: FEHLER: %s\n", __FILE__, __LINE__, #bedingung);  \
        }                                                                                 \
    } while (0)

#define CHECK_EQ(a, b)                                                                    \
    do {                                                                                  \
        ++minitest::pruefungen();                                                         \
        const auto va_ = (a);                                                             \
        const auto vb_ = (b);                                                             \
        if (!(va_ == vb_)) {                                                              \
            ++minitest::fehler();                                                         \
            std::fprintf(stderr, "%s:%d: FEHLER: %s == %s (%s vs %s)\n", __FILE__,        \
                         __LINE__, #a, #b, std::to_string(va_).c_str(),                   \
                         std::to_string(vb_).c_str());                                    \
        }                                                                                 \
    } while (0)

#define TEST_ENDE()                                                                       \
    do {                                                                                  \
        std::printf("%d Pruefungen, %d Fehler\n", minitest::pruefungen(),                \
                    minitest::fehler());                                                  \
        return minitest::fehler() == 0 ? 0 : 1;                                           \
    } while (0)
