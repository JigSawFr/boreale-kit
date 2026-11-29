// festive — see festive.hpp.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "util/festive.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace festive
{

bool is_christmas(int month, int day)
{
    return month == 12 && day >= 1 && day <= 28;
}

bool is_greeting_day(int month, int day)
{
    return month == 12 && day >= 24 && day <= 26;
}

std::string day_key(int year, int month, int day)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
    return buffer;
}

bool greeting_due(int year, int month, int day, const std::string& last)
{
    return is_greeting_day(month, day) && last != day_key(year, month, day);
}

float bulb_light(int index, double seconds, bool chase)
{
    if (!chase)
        return 1.0f;
    const double tau  = 6.283185307179586;
    const double wave = 0.5 + 0.5 * std::cos(tau * ((index % 5) / 5.0 - seconds / 2.5));
    return (float)(0.4 + 0.6 * wave * wave);
}

float fir_height(int index)
{
    uint32_t x = (uint32_t)index * 0x9e3779b9u + 0x165667b1u;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return 15.0f + 10.0f * (float)(x >> 8) / 16777216.0f;
}

}   // namespace festive
