// ntp_pick_flow — the time server picker (region, then server) and the
// agent's copy of the choice, the same in every app. One setting: the app's
// (kit_settings: ntp_server, custom_servers); the agent's `ntp_server`
// (agent.conf, written by ui::app_hooks::save_agent_ntp) only follows it.
// Copyright (C) 2026 JigSawFr, (C) 2026 Taylor.  GPLv3-or-later (see LICENSE).
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace ntp_pick
{
// The server in use: the setting, or the pool of the console's region.
std::string current_server();

// Its localised name.
std::string region_label(const std::string& id);
// The pickers' icons: a server's flag or globe, a region's first server's.
std::string host_icon(const std::string& host);
std::string region_icon(const std::string& id);

// Region picker, then server picker. `host` is the current server, `custom`
// the saved ones (a "Saved servers" region while there are some); `done`
// receives the one the user picked, on the UI thread.
void choose(const std::string& host, const std::vector<std::string>& custom,
            std::function<void(const std::string& host)> done);

// The whole choice: picks from the current server and the saved ones, keeps it
// in the settings (saved), then makes the agent follow. `done` (may be empty)
// runs on the UI thread once the agent's file is written.
void pick_server(std::function<void()> done = {});

// Make the agent's time server the one the app uses, written off the UI thread
// and only when the two differ. Not while the app is read-only, or when the
// app gives no way to write it, or when a newer version wrote agent.conf.
// `done` (may be empty) runs on the UI thread after the write.
void follow_agent(const std::string& host, std::function<void()> done = {});
}   // namespace ntp_pick
