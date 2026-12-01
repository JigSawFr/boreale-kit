// festive_overlay — the Christmas decor over the screens, 1 to 28 December:
// a garland of lights along the top whose bulbs chase one another, a row of
// firs (a few lit) along the bottom, snow falling over the screen, a sleigh
// with two reindeer flying over the firs every so often, and a greeting, once each on 24, 25 and 26 December (a marker file keeps the last day said). Drawn in
// code over everything (Aurore's Application::getOverlayDrawEvent), so no
// picture is shipped. Lit and still when motion is not allowed; the chase
// stops after a minute without input (nothing then asks for a frame).
// The rules (days, brightness, heights) are util/festive, host-tested.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

namespace ui
{

// Once at start-up (after Application::init): from then on the decor comes on
// by itself in the days it belongs to. Does nothing the rest of the year.
void festive_install();

}   // namespace ui
