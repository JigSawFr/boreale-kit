// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "util/log_tail.hpp"

#include <cstdio>
#include <vector>

#include "action/log_logic.hpp"

namespace log_tail
{

bool read_end(const std::string& path, size_t max_bytes, std::string* out, bool* cut)
{
    out->clear();
    if (cut) *cut = false;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    long size = 0;
    if (std::fseek(f, 0, SEEK_END) == 0) size = std::ftell(f);
    long from = size > (long)max_bytes ? size - (long)max_bytes : 0;
    if (size < 0 || std::fseek(f, from, SEEK_SET) != 0) {
        std::fclose(f);
        return false;
    }
    std::string data((size_t)(size - from), '\0');
    const size_t got = data.empty() ? 0 : std::fread(&data[0], 1, data.size(), f);
    std::fclose(f);
    data.resize(got);
    if (from > 0) {
        // Starts inside a line: leave it out.
        const size_t nl = data.find('\n');
        data.erase(0, nl == std::string::npos ? data.size() : nl + 1);
        if (cut) *cut = true;
    }
    *out = std::move(data);
    return true;
}

std::string read(const std::string& base, size_t max_lines, size_t max_bytes, unsigned max_files)
{
    // Newest file first, each older one put before what is already there.
    std::string text;
    size_t lines = 0;
    for (unsigned n = 0; n <= max_files && lines < max_lines; n++) {
        const std::string path = n == 0 ? base : base + "." + std::to_string(n);
        std::string part;
        bool cut = false;
        if (!read_end(path, max_bytes, &part, &cut)) {
            if (n == 0) continue;   // the current file may not be written yet
            break;
        }
        size_t count = 0;
        for (char c : part) count += c == '\n';
        text = part + text;
        lines += count;
    }
    return log_logic::last_lines(text, max_lines);
}

std::string read_all(const std::string& base, size_t max_bytes, unsigned max_files, bool* cut)
{
    if (cut) *cut = false;
    std::string text;
    for (unsigned n = 0; n <= max_files && text.size() < max_bytes; n++) {
        const std::string path = n == 0 ? base : base + "." + std::to_string(n);
        std::string part;
        bool partial = false;
        if (!read_end(path, max_bytes - text.size(), &part, &partial)) {
            if (n == 0) continue;   // the current file may not be written yet
            break;
        }
        text = part + text;
        if (partial) {
            // Older bytes of this file, and every older file, did not fit.
            if (cut) *cut = true;
            break;
        }
    }
    return text;
}

}   // namespace log_tail
