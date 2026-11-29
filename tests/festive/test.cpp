// Host tests for source/util/festive.cpp: the days the decor is on, the
// chase of the garland's lights and the firs' heights.
#include "check.h"

#include "util/festive.hpp"

static void test_days()
{
    CHECK(festive::is_christmas(12, 1) && festive::is_christmas(12, 24) && festive::is_christmas(12, 28));
    CHECK(!festive::is_christmas(11, 30) && !festive::is_christmas(12, 29) && !festive::is_christmas(12, 31));
    CHECK(!festive::is_christmas(1, 5) && !festive::is_christmas(6, 15));
}

static void test_greeting()
{
    CHECK(festive::is_greeting_day(12, 24) && festive::is_greeting_day(12, 25) && festive::is_greeting_day(12, 26));
    CHECK(!festive::is_greeting_day(12, 23) && !festive::is_greeting_day(12, 27) && !festive::is_greeting_day(11, 25));
    CHECK(festive::day_key(2026, 12, 5) == "2026-12-05");
    // Once a day: due until that day is kept, due again the next greeting day
    CHECK(festive::greeting_due(2026, 12, 24, ""));
    CHECK(!festive::greeting_due(2026, 12, 24, "2026-12-24"));
    CHECK(festive::greeting_due(2026, 12, 25, "2026-12-24"));
    CHECK(!festive::greeting_due(2026, 12, 23, "") && !festive::greeting_due(2026, 12, 27, ""));
    CHECK(festive::greeting_due(2027, 12, 24, "2026-12-24"));   // the next year
}

static void test_lights()
{
    // Steady when motion is not allowed
    for (int i = 0; i < 12; i++)
        CHECK(festive::bulb_light(i, 3.7, false) == 1.0f);
    // Chasing: always between 0.4 and 1, and not every bulb the same at once
    bool differ = false;
    for (int i = 0; i < 12; i++)
    {
        const float light = festive::bulb_light(i, 1.3, true);
        CHECK(light >= 0.4f - 1e-6f && light <= 1.0f + 1e-6f);
        differ = differ || light != festive::bulb_light(0, 1.3, true);
    }
    CHECK(differ);
    // A wave every 2.5 seconds, five bulbs to a wave
    CHECK(festive::bulb_light(3, 0.0, true) == festive::bulb_light(8, 0.0, true));
    CHECK(festive::bulb_light(2, 0.0, true) != festive::bulb_light(2, 0.6, true));
}

static void test_firs()
{
    for (int i = 0; i < 200; i++)
    {
        const float h = festive::fir_height(i);
        CHECK(h >= 15.0f && h <= 25.0f);
        CHECK(h == festive::fir_height(i));   // a function of the place only
    }
}

int main()
{
    test_days();
    test_greeting();
    test_lights();
    test_firs();
    CHECK_DONE("festive days, chase of the lights and heights of the firs assertions passed");
}
