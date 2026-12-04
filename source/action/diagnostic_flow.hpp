// diagnostic_flow — the diagnostic report built off the UI thread: its queries
// of the console and its files on the SD card take a while (seen: 700 ms on
// the Developer screen), a frame must not wait for them.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <functional>
#include <string>

namespace diagnostic_flow
{
// What the app gives the report is read at once, on the UI thread; the rest
// is built on a thread of its own behind a waiting toast, and `done` gets the
// report back on the UI thread. Asked again while one is being built, the
// second `done` waits for the same report (one build, one toast).
void build(std::function<void(const std::string& report)> done);
}   // namespace diagnostic_flow
