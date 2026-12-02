// log_config — what Preferences › Logs sets, as the journal takes it: the
// level's name ("error", "warn", "info", "debug", "verbose") and the rotation's limits, checked
// and clamped, and what the picker offers. Debug and Verbose are developer
// levels: they are offered, and kept, only while developer mode is on.
// Plain C++ (no Aurore): host-tested (tests/log_config).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <string>
#include <vector>

#include "util/session_log.hpp"

namespace log_config
{

// The level names the picker offers, in order: error, warn, info, and debug
// and verbose only with developer mode.
std::vector<std::string> levels(bool dev_mode);

// The level to keep in the settings: `saved` when it is one of levels(), else
// "info" (an unknown name, or debug or verbose once developer mode went off).
std::string effective_level(const std::string& saved, bool dev_mode);

// The journal's configuration for these settings: the effective level, the
// size and the number of files clamped to boreale-link's limits.
session_log::Config resolve(const std::string& level, bool dev_mode, int max_kb, int keep_files);

// What Aurore's Logger must let through for that level: Info at least (the
// memory kept for crash reports takes up to Info whatever the file keeps),
// Debug or Verbose when the file wants it. Returned as session_log::INFO, DEBUG
// or VERBOSE.
int logger_level(const session_log::Config& cfg);

}   // namespace log_config
