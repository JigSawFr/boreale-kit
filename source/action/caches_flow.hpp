// caches_flow — what the developer mode counts of the caches, for the
// "caches" section of the diagnostic report: the textures Aurore keeps (count
// and bytes), how many times the glyph atlas was started over and the app's
// icon folder (ui::app_hooks::icon_cache_stats). Counting costs a call per
// texture added, so it runs in developer mode only.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

namespace caches_flow
{

// Starts or stops counting as the developer mode says, and adds the section to
// the report once. At start-up, and whenever the mode changes (with
// frame_stats_flow::apply, which calls it).
void apply();

}   // namespace caches_flow
