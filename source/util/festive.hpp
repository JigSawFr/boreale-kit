// festive — the Christmas decor's rules, apart from the drawing (ui/festive_overlay):
// the days it is on, how bright each bulb of the garland is while the lights
// chase one another, and the firs' heights. Plain C++ so the host tests can
// run it (tests/festive).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

namespace festive
{

// 1 to 28 December (Aurore's christmas preset runs the same days); month is 1..12.
bool is_christmas(int month, int day);

// A bulb's brightness, 0.4 to 1: the lights chase along the garland, five
// bulbs to a wave, one wave every 2.5 seconds. `chase` false (motion is not
// allowed): every bulb lit, steady.
float bulb_light(int index, double seconds, bool chase);

// A fir's height in layout units, 15 to 25, a function of its place only.
float fir_height(int index);

}   // namespace festive
