// diagnostics_logic — the parts of the diagnostic report (util/diagnostics)
// that read nothing themselves: sizes, the storage's name, the game patches'
// line. Plain C++ for the host tests (tests/diagnostics_logic).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "util/patches.hpp"
#include "core/sysinfo.h"

namespace diagnostic
{

// The storage the console started from, as the reports name it: "emuMMC",
// "sysMMC", nullptr when unknown.
const char* storage_name(SysStorage storage);

// "1.5 GiB", "312.4 MiB", "18 KiB" (rounded up).
std::string bytes(uint64_t n);

// The text up to its first line end (all of it without one).
std::string first_line(const std::string& text);

// The "last crash" section of the report: the newest crash file `name` whole
// (its summary, the backtrace, the registers), cut after `max_bytes` with a
// line saying how much was left out; "" without a crash file (`name` empty).
// An empty `text` says the file could not be read. Ends with a blank line.
std::string crash_section(const std::string& name, const std::string& text, size_t max_bytes = 16384);

// What the developer mode counts of the caches: the textures kept (count and
// bytes, `textures` -1 when not counted), how many times the glyph atlas was
// filled and started over (-1 when the build cannot say) and the app's icon
// folder (`icon_files` -1 when the app gives none).
struct Caches
{
    int64_t  textures      = -1;
    uint64_t texture_bytes = 0;
    int64_t  atlas_resets  = -1;
    int64_t  icon_files    = -1;
    uint64_t icon_bytes    = 0;
};

// The "caches" section of the report, ending with a blank line; "" when
// nothing is counted (outside developer mode).
std::string caches_section(const Caches& c);

// The game patches' line of the report: sys-patch's state and why, its log,
// each module, what it left unpatched and the sigpatch files found (no
// personal data).
std::string patch_line(const patches::Report& pr);

}   // namespace diagnostic
