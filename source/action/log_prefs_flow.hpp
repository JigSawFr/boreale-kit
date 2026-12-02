// log_prefs_flow — Preferences › Logs: what the journals record and how their
// files rotate, for the app (util/session_log, by log_settings_flow) and, when the app
// has a remote link agent (ui::app_hooks::save_agent_log), for it too.
// Debug and Verbose are developer levels: offered, and kept, only while
// developer mode is on. apply() runs at start-up, when a setting changes and
// when developer mode goes on or off.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace log_prefs_flow
{

// Puts the settings into effect: the app's journal and Aurore's level, then
// the agent's file. Cheap when nothing changed.
void apply();

// The level in effect ("error" … "verbose"), its label and its place in
// log_logic::Level.
std::string level();
int         level_index();
std::string level_label(int index);
std::string size_text(int kb);

// The pickers; the setting is saved and applied at once, then `done` runs.
void pick_level(std::function<void()> done);
void pick_max_kb(std::function<void()> done);
void pick_keep_files(std::function<void()> done);

// The choices of the two limits.
extern const int MAX_KB[5];
extern const int KEEP_FILES[5];

}   // namespace log_prefs_flow
