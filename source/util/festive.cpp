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

bool is_halloween(int month, int day)
{
    return month == 10 && day >= 24 && day <= 31;
}

namespace
{

// Days since 1970-01-01 of a civil date (proleptic Gregorian)
long days_from_civil(int y, int m, int d)
{
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

struct NewYear
{
    int year, month, day;
};
// The first day of the Lunar New Year (Chinese calendar), 2027 to 2035
const NewYear NEW_YEARS[] = {
    { 2027, 2, 6 }, { 2028, 1, 26 }, { 2029, 2, 13 }, { 2030, 2, 3 }, { 2031, 1, 23 },
    { 2032, 2, 11 }, { 2033, 1, 31 }, { 2034, 2, 19 }, { 2035, 2, 8 },
};

}   // namespace

bool is_lunar_new_year(int year, int month, int day)
{
    const long today = days_from_civil(year, month, day);
    for (const NewYear& n : NEW_YEARS)
    {
        const long delta = today - days_from_civil(n.year, n.month, n.day);
        if (delta >= 0 && delta <= 14)
            return true;
    }
    return false;
}

Season season(int year, int month, int day)
{
    if (is_christmas(month, day))
        return Season::CHRISTMAS;
    if (is_halloween(month, day))
        return Season::HALLOWEEN;
    if (is_lunar_new_year(year, month, day))
        return Season::LUNAR_NEW_YEAR;
    return Season::NONE;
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

namespace
{
Skyline candidate(int index)
{
    const float u = unit((uint32_t)index, 7);
    return u < 0.50f ? Skyline::FIR : (u < 0.76f ? Skyline::HOUSE : (u < 0.92f ? Skyline::LAMP : Skyline::SNOWMAN));
}
}   // namespace

Skyline skyline(int index)
{
    const Skyline kind = candidate(index);
    if ((kind == Skyline::LAMP || kind == Skyline::SNOWMAN) && index > 0 && candidate(index - 1) == kind)
        return Skyline::FIR;
    return kind;
}

Ground ground_for(float width, const float* from, const float* to, int n)
{
    Ground ground;
    ground.width = width;
    for (int i = 0; i < n && ground.spans < GROUND_SPANS; i++)
    {
        if (to[i] <= from[i])
            continue;
        ground.from[ground.spans] = from[i];
        ground.to[ground.spans]   = to[i];
        ground.spans++;
    }
    ground.tree_x = width * BIG_TREE_AT;
    if (!under_hint(ground, ground.tree_x, BIG_TREE_CLEAR))
        return ground;
    // The widest stretch between the hints (and the edges), less a clearing
    // on each side
    float best = 0.0f;
    float left = 0.0f;
    for (int i = 0; i <= ground.spans; i++)
    {
        const float right = i < ground.spans ? ground.from[i] : width;
        const float room  = right - left - 2.0f * BIG_TREE_CLEAR;
        if (room > best)
        {
            best          = room;
            ground.tree_x = (left + right) / 2.0f;
        }
        if (i < ground.spans)
            left = std::fmax(left, ground.to[i]);
    }
    return ground;
}

bool under_hint(const Ground& ground, float x, float margin)
{
    for (int i = 0; i < ground.spans; i++)
        if (x > ground.from[i] - margin && x < ground.to[i] + margin)
            return true;
    return false;
}

Skyline skyline_at(int index, float x, const Ground& ground)
{
    if (std::fabs(x - ground.tree_x) < BIG_TREE_CLEAR)
        return Skyline::NONE;
    const Skyline kind = skyline(index);
    if (kind != Skyline::FIR && under_hint(ground, x, 6.0f))
        return Skyline::FIR;
    return kind;
}

bool is_night(int hour)
{
    return hour >= 17 || hour < 8;
}

bool window_lit(int index, int hour)
{
    if (!is_night(hour))
        return false;
    const float dark_share = (hour >= 23 || hour < 6) ? 0.45f : 0.2f;
    return unit((uint32_t)index, 9) >= dark_share;
}

float smoke_rise(int index, int puff, double seconds)
{
    const double t = seconds / 3.5 + (double)puff / SMOKE_PUFFS + unit((uint32_t)index, 10);
    return (float)(t - std::floor(t));
}

float car_progress(double seconds)
{
    // Not with the sleigh's first flight: the car comes first, a while in
    const double t = std::fmod(seconds + 11.0, CAR_EVERY) - (CAR_EVERY - CAR_DRIVE);
    if (t < 0.0)
        return -1.0f;
    return (float)(t / CAR_DRIVE);
}

float house_height(int index)
{
    return 14.0f + 8.0f * unit((uint32_t)index, 8);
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

float lantern_sway(int index, double seconds)
{
    const double hz = 0.18 + 0.1 * unit((uint32_t)index, 14);
    return 0.07f * (float)std::sin(6.283185307179586 * (seconds * hz + unit((uint32_t)index, 15)));
}

Bat bat(int index, double seconds, float width, float height)
{
    const uint32_t i   = (uint32_t)index;
    const double every = 19.0 + 7.0 * index;
    const double t     = std::fmod(seconds, every) - (every - 9.0);
    Bat b{ false, 0.0f, 0.0f, 0.0f };
    if (t < 0.0)
        return b;
    const float p   = (float)(t / 9.0);
    const bool left = index % 2 == 0;
    b.visible       = true;
    b.x             = left ? -30.0f + (width + 60.0f) * p : width + 30.0f - (width + 60.0f) * p;
    b.y             = 40.0f + (height * 0.35f) * unit(i, 16) + 16.0f * (float)std::sin(6.283185307179586 * (p * 2.0 + unit(i, 17)));
    b.flap          = (float)std::sin(6.283185307179586 * seconds * 4.0);
    return b;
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
