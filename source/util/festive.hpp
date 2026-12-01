// festive — the Christmas decor's rules, apart from the drawing (ui/festive_overlay):
// the days it is on, the days the greeting is said, how bright each bulb of the garland is while the lights
// chase one another, the firs' heights, where each snowflake is at a given
// second, when the sleigh flies over and how the decor fades out when nobody
// touches the console. Plain C++ so the host tests can run it (tests/festive).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <string>

namespace festive
{

// 1 to 28 December (Aurore's christmas preset runs the same days); month is 1..12.
bool is_christmas(int month, int day);

// The other seasons the decor knows: Halloween (24 to 31 October: cobwebs,
// pumpkins, bats) and the Lunar New Year (from the day itself, 15 days to the
// Lantern Festival: red lanterns). The Lunar New Year days are a table, 2027 to
// 2035 (nothing outside it: a later release adds the years).
enum class Season
{
    NONE,
    CHRISTMAS,
    HALLOWEEN,
    LUNAR_NEW_YEAR
};
bool is_halloween(int month, int day);
bool is_lunar_new_year(int year, int month, int day);
// Which season, if any, a day is in (month 1..12).
Season season(int year, int month, int day);

// A lantern's swing, in radians (-0.07 to 0.07), slow and out of step with its neighbours.
float lantern_sway(int index, double seconds);

// A bat: three of them cross the upper part of the screen, each on its own
// cycle (one flight of 9 seconds every 19, 26 or 33 seconds, never at the very
// start), left to right or right to left, with a wingbeat (flap, -1 to 1).
// `visible` false while it is not in the sky.
constexpr int BATS = 3;
struct Bat
{
    bool visible;
    float x, y;
    float flap;
};
Bat bat(int index, double seconds, float width, float height);

// The days the greeting is said, once each: 24, 25 and 26 December.
bool is_greeting_day(int month, int day);
// "YYYY-MM-DD", what the marker file keeps of the last day greeted.
std::string day_key(int year, int month, int day);
// Whether the greeting is due: a greeting day not greeted yet (`last` is the
// marker file's text, "" without one).
bool greeting_due(int year, int month, int day, const std::string& last);

// A bulb's brightness, 0.4 to 1: the lights chase along the garland, five
// bulbs to a wave, one wave every 2.5 seconds. `chase` false (motion is not
// allowed): every bulb lit, steady.
float bulb_light(int index, double seconds, bool chase);

// A fir's height in layout units, 15 to 25, a function of its place only.
float fir_height(int index);

// How many snowflakes a screen `width` layout units wide gets (at most
// MAX_FLAKES; a narrow window gets fewer, never none above 0 width).
constexpr int MAX_FLAKES = 40;
int flake_count(float width);

// One snowflake: where it is (layout units) and how it looks. A function of its
// place in the sky (`index`), the time and the screen only, so nothing is
// kept between frames. It falls at its own pace, sways and drifts with a light
// wind, and starts again from the top (y runs from -4 to height + 4).
struct Flake
{
    float x, y;
    float radius;   // 1.4 to 3
    float alpha;    // 0.5 to 0.9
};
Flake snowflake(int index, double seconds, float width, float height);

// Stars for a dark screen: how many a screen `width` wide gets (at most MAX_STARS)
// and where each one is, how big and how bright it is at a given second. A
// star keeps its place in the upper part of the screen (the top 60 %, under the
// garland) and twinkles at its own pace; a function of its index, the time and
// the screen only.
constexpr int MAX_STARS = 28;
int star_count(float width);
struct Star
{
    float x, y;
    float radius;   // 0.8 to 1.9
    float alpha;    // 0.1 to 0.9 as it twinkles
};
Star star(int index, double seconds, float width, float height);

// The sleigh flies over the forest from left to right every SLEIGH_EVERY
// seconds, for SLEIGH_FLIGHT seconds. Its progress across the screen, 0 to 1,
// or -1 while it is not in the sky.
constexpr double SLEIGH_EVERY  = 50.0;
constexpr double SLEIGH_FLIGHT = 16.0;
// On 24 and 25 December it comes twice as often (SLEIGH_EVERY / 2) and drops gifts.
constexpr double SLEIGH_EVERY_GIFTS = 25.0;
float sleigh_progress(double seconds, bool gift_day = false);

// 24 and 25 December: the sleigh comes more often and drops gifts.
bool is_gift_day(int month, int day);

// The gifts it drops during a flight: GIFT_SLOTS of them, the first at a fifth of
// the way across, then every fifth, each falling for GIFT_FALL of the flight.
constexpr int GIFT_SLOTS   = 4;
constexpr float GIFT_FALL  = 0.09f;
// Where slot `slot` leaves the sleigh, 0 to 1 across the screen.
float gift_drop_at(int slot);
// How far slot `slot`'s gift has fallen at flight progress `progress` (0 just
// left the sleigh, 1 in the firs, accelerating as it falls), or -1 when it is not
// in the air (not yet dropped, or landed).
float gift_fall(float progress, int slot);

// How much of the moving decor (snow, sleigh) is drawn, 0 to 1: all of it
// while the console is used, fading out over the last FADE_SECONDS before
// `idle_limit` seconds without input, none after. `idle` is the seconds since
// the last input.
constexpr double FADE_SECONDS = 3.0;
float motion_fade(double idle, double idle_limit);

// What stands at a place along the bottom edge: a fir (half of them), a
// house, a lamp post or now and then a snowman. A function of the place
// only, with never two lamp posts nor two snowmen side by side.
enum class Skyline
{
    FIR,
    HOUSE,
    LAMP,
    SNOWMAN,
    NONE    // the clearing around the big tree
};
Skyline skyline(int index);

// The big decorated tree stands at this share of the width (left of the
// apps' hints, right of their clock), the places within BIG_TREE_CLEAR of it
// left empty.
constexpr float BIG_TREE_AT    = 0.3f;
constexpr float BIG_TREE_CLEAR = 22.0f;

// The bottom edge of one screen: its width, where the app's hints stand over
// it (their spans along x, at most GROUND_SPANS) and where the big tree goes.
constexpr int GROUND_SPANS = 8;
struct Ground
{
    float width  = 0.0f;
    float tree_x = 0.0f;
    int spans    = 0;
    float from[GROUND_SPANS] = {};
    float to[GROUND_SPANS]   = {};
};

// The ground of a screen `width` wide under `n` hints spanning from[i] to
// to[i] (left to right): the big tree at BIG_TREE_AT of the width, or, when a
// hint stands there, in the middle of the widest stretch the hints leave.
Ground ground_for(float width, const float* from, const float* to, int n);

// Whether `x` is under a hint, or within `margin` of one.
bool under_hint(const Ground& ground, float x, float margin);

// skyline(index) for a place drawn at `x` on `ground`: NONE in the big tree's
// clearing, and under a hint a fir in place of a house, a lamp post or a
// snowman, so those stand between the hints.
Skyline skyline_at(int index, float x, const Ground& ground);

// Night by the console's clock: from 17:00 to 7:59. The windows and the lamp
// posts are lit only then.
bool is_night(int hour);
// Whether the window of the house at `index` is lit at `hour`: none by day,
// most at night, fewer after 23:00 (a function of the place and the hour).
bool window_lit(int index, int hour);

// The chimney smoke: SMOKE_PUFFS puffs over a house, each rising 0 to 1 and
// starting again (a function of the place and the time).
constexpr int SMOKE_PUFFS = 3;
float smoke_rise(int index, int puff, double seconds);

// A small car drives along the road from right to left every CAR_EVERY
// seconds, for CAR_DRIVE seconds. Its progress, 0 to 1, or -1 while it is not
// on the road.
constexpr double CAR_EVERY = 37.0;
constexpr double CAR_DRIVE = 12.0;
float car_progress(double seconds);

// A house's height in layout units, 14 to 22, a function of its place only.
float house_height(int index);

}   // namespace festive
