// festive — the Christmas decor's rules, apart from the drawing (ui/festive_overlay):
// the days it is on, the days the greeting is said, how bright each bulb of the garland is while the lights
// chase one another, and the firs' heights. Plain C++ so the host tests can
// run it (tests/festive).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <string>

namespace festive
{

// 1 to 28 December (Aurore's christmas preset runs the same days); month is 1..12.
bool is_christmas(int month, int day);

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

}   // namespace festive
