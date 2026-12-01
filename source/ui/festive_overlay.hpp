// festive_overlay — the Christmas decor over the screens, 1 to 28 December:
// a garland of lights along the top whose bulbs chase one another, a row of
// firs (a few lit) along the bottom, snow falling over the screen, a sleigh
// with two reindeer flying over the firs every so often, and a greeting, once each on 24, 25 and 26 December (a marker file keeps the last day said). Drawn in
// code over everything (Aurore's Application::getOverlayDrawEvent), so no
// picture is shipped. Lit and still when motion is not allowed; the chase
// stops after a minute without input (nothing then asks for a frame).
// The rules (days, brightness, heights) are util/festive, host-tested.
// Off when kit_settings::Settings::festive is (Preferences › Seasonal decor):
// nothing drawn, no frame asked, no greeting.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <string>

namespace ui
{

// Once at start-up (after Application::init): from then on the decor comes on
// by itself in the days it belongs to. Does nothing the rest of the year,
// but for its line in the − menu (ui::quick_settings), on or off.
void festive_install();

// The texts of the app's switch in Preferences (config festive): its label
// ("Seasonal decor") and its hint, in the app's language (kit_text).
std::string festive_setting_label();
std::string festive_setting_hint();

}   // namespace ui
