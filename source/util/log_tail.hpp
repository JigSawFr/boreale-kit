// log_tail — the end of a journal for the Journal screen: the last lines of
// a rotating file (util/session_log's, the agent's: <base>, then <base>.1,
// <base>.2 … older), read from the end, whole lines only. Plain C++, no
// Aurore: host-tested (tests/log_logic).
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <cstddef>
#include <string>

namespace log_tail
{

// The last `max_lines` lines of <base> and, when it holds fewer, of the
// rotated files before it (at most `max_files` of them), oldest first, each
// file read from its last `max_bytes` bytes. {} when none can be read.
std::string read(const std::string& base, size_t max_lines, size_t max_bytes = 256 * 1024, unsigned max_files = 4);

// The whole of <base> and of the rotated files before it (<base>.1 … at most
// `max_files`), oldest first, newest bytes first when `max_bytes` cannot hold
// them all: what the journal holds of a run, for a share or an export, not
// only the lines the screen shows. *cut tells whether older lines were left
// out. {} when none can be read.
std::string read_all(const std::string& base, size_t max_bytes, unsigned max_files, bool* cut = nullptr);

// The last `max_bytes` of one file, from a whole line; false when it cannot
// be opened. `cut` tells whether its beginning was left out.
bool read_end(const std::string& path, size_t max_bytes, std::string* out, bool* cut = nullptr);

}   // namespace log_tail
