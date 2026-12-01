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

namespace
{

// A number 0 to 1 that depends only on `index` and `salt`
float unit(uint32_t index, uint32_t salt)
{
    uint32_t x = index * 0x9e3779b9u + salt * 0x85ebca6bu + 0x165667b1u;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return (float)(x >> 8) / 16777216.0f;
}

}   // namespace

float fir_height(int index)
{
    return 15.0f + 10.0f * unit((uint32_t)index, 0);
}

int flake_count(float width)
{
    if (width <= 0.0f)
        return 0;
    const int n = (int)(width / 32.0f);
    return n < 1 ? 1 : (n > MAX_FLAKES ? MAX_FLAKES : n);
}

Flake snowflake(int index, double seconds, float width, float height)
{
    const uint32_t i     = (uint32_t)index;
    const float span     = height + 8.0f;
    const float speed    = 18.0f + 30.0f * unit(i, 1);                 // layout units a second
    const float fall     = std::fmod(unit(i, 2) * span + speed * (float)std::fmod(seconds, 100000.0), span);
    const float wind     = 5.0f;                                       // a light drift to the right
    const double sway_hz = 0.15 + 0.2 * unit(i, 3);
    const float sway     = 6.0f + 8.0f * unit(i, 4);
    const double phase   = unit(i, 5);
    const float drift    = std::fmod(unit(i, 6) * width + wind * (float)std::fmod(seconds, 100000.0), width);
    Flake flake;
    flake.x      = drift + sway * (float)std::sin(6.283185307179586 * (seconds * sway_hz + phase));
    flake.y      = fall - 4.0f;
    flake.radius = 1.4f + 1.6f * unit(i, 7);
    flake.alpha  = 0.5f + 0.4f * unit(i, 8);
    return flake;
}

int star_count(float width)
{
    if (width <= 0.0f)
        return 0;
    const int n = (int)(width / 45.0f);
    return n < 1 ? 1 : (n > MAX_STARS ? MAX_STARS : n);
}

Star star(int index, double seconds, float width, float height)
{
    const uint32_t i   = (uint32_t)index;
    const double hz    = 0.2 + 0.4 * unit(i, 11);
    const double wave  = 0.5 + 0.5 * std::sin(6.283185307179586 * (seconds * hz + unit(i, 12)));
    Star s;
    s.x      = 8.0f + (width - 16.0f) * unit(i, 9);
    s.y      = 28.0f + (height * 0.6f - 28.0f) * unit(i, 10);
    s.radius = 0.8f + 1.1f * unit(i, 13);
    s.alpha  = 0.1f + 0.8f * (float)(wave * wave);
    return s;
}

bool is_gift_day(int month, int day)
{
    return month == 12 && (day == 24 || day == 25);
}

float gift_drop_at(int slot)
{
    return 0.2f * (float)(slot + 1);
}

float gift_fall(float progress, int slot)
{
    const float u = (progress - gift_drop_at(slot)) / GIFT_FALL;
    if (progress < 0.0f || u < 0.0f || u >= 1.0f)
        return -1.0f;
    return u * u;
}

float sleigh_progress(double seconds, bool gift_day)
{
    // The first flight comes a good while after the start, not at once
    const double every = gift_day ? SLEIGH_EVERY_GIFTS : SLEIGH_EVERY;
    const double t     = std::fmod(seconds, every) - (every - SLEIGH_FLIGHT);
    if (t < 0.0)
        return -1.0f;
    return (float)(t / SLEIGH_FLIGHT);
}

float motion_fade(double idle, double idle_limit)
{
    const double left = idle_limit - idle;
    if (left <= 0.0)
        return 0.0f;
    return left >= FADE_SECONDS ? 1.0f : (float)(left / FADE_SECONDS);
}

}   // namespace festive
