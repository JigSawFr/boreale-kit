// The "Updates" lines every app shows in About: check now (with the day of
// the last check), check every day, how an update is installed, and the
// app's own entry in sphaira's GitHub menu. The same four lines, words and
// order in every app; what an app adds (the console's system update, the
// other homebrews) goes after them, in its own lines.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <aurore.hpp>
#include <functional>

namespace updates_rows
{

// The ids of the lines, for the app's cadran::List::apply (icons): the
// kit gives them these ids so that the app need not know the views.
inline constexpr const char* ID_CHECK   = "ab_update";
inline constexpr const char* ID_DAILY   = "ab_update_daily";
inline constexpr const char* ID_VIA     = "ab_update_via";
inline constexpr const char* ID_SPHAIRA = "ab_sphaira_entry";

// The icons the lines take, to give to cadran::List::apply with the app's own.
struct Icon
{
    const char* id;
    const char* icon;
};
inline constexpr Icon ICONS[] = { { ID_CHECK, "download" }, { ID_DAILY, "calendar" }, { ID_VIA, "server" }, { ID_SPHAIRA, "download" } };

struct Rows
{
    aurore::DetailCell*  check   = nullptr;
    aurore::BooleanCell* daily   = nullptr;
    aurore::DetailCell*  via     = nullptr;
    aurore::BooleanCell* sphaira = nullptr;
};

// Adds the header and the four lines to the end of `column`. `refresh` runs
// after a change of how an update is installed (the app reads its screen
// again); null does nothing.
Rows add(aurore::Box* column, std::function<void()> refresh = nullptr);

// Reads the settings again into the lines: the day of the last check, the way
// chosen, the switches. Call it from the screen's refresh.
void refresh(const Rows& rows);

// "Last checked 2026-12-02", or "" before the first check.
std::string last_checked_text();

}   // namespace updates_rows
