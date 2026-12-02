// Copyright (C) 2026 JigSawFr, (C) 2026 Taylor.  GPLv3-or-later (see LICENSE).
#include "util/diagnostics_logic.hpp"

#include <format>
#include <utility>

namespace diagnostic
{

const char* storage_name(SysStorage storage)
{
    switch (storage) {
        case SysStorage_EmuMMC: return "emuMMC";
        case SysStorage_SysMMC: return "sysMMC";
        default:                return nullptr;
    }
}

std::string bytes(uint64_t n)
{
    if (n >= (1ULL << 30)) return std::format("{:.1f} GiB", (double)n / (1ULL << 30));
    if (n >= (1ULL << 20)) return std::format("{:.1f} MiB", (double)n / (1ULL << 20));
    return std::format("{} KiB", (n + 1023) / 1024);
}

std::string first_line(const std::string& text)
{
    return text.substr(0, text.find('\n'));
}

std::string crash_section(const std::string& name, const std::string& text, size_t max_bytes)
{
    if (name.empty()) return "";
    std::string out = "=== last crash: " + name + " ===\n";
    if (text.empty()) return out + "(cannot be read)\n\n";
    if (text.size() <= max_bytes) {
        out += text;
    } else {
        out += text.substr(0, max_bytes);   // the summary and the backtrace come first
        if (out.back() != '\n') out += '\n';
        out += "[cut: " + bytes(text.size() - max_bytes) + " left out]\n";
    }
    if (out.back() != '\n') out += '\n';
    return out + "\n";
}

std::string patch_line(const patches::Report& pr)
{
    std::string files, gaps;
    for (const auto& f : pr.files) files += (files.empty() ? "" : ",") + f;
    for (const auto& g : pr.gaps) gaps += (gaps.empty() ? " (not patched: " : ", ") + g;
    if (!gaps.empty()) gaps += ")";
    static const char* const STATUS[] = { "none", "sys-patch", "sys-patch incomplete", "sigpatch files only" };
    static const char* const ISSUE[]  = { "none", "not at boot", "no log", "stale log", "skipped", "not patched" };
    return std::format(
        "{} (issue: {}; sys-patch installed={} boot2={} log={}{}; fs={} ldr={} es={}{}; files={})",
        STATUS[std::to_underlying(patches::status(pr))], ISSUE[std::to_underlying(patches::issue(pr))],
        pr.syspatch_installed ? 1 : 0, pr.syspatch_at_boot ? 1 : 0,
        !pr.log_present ? "none" : (pr.log_current ? "current" : "stale"),
        pr.log_present ? std::format(" fw={} emummc={} version={}", pr.log_fw, pr.log_emummc ? 1 : 0,
                                     pr.log_version.empty() ? std::string("?") : pr.log_version)
                       : std::string(),
        patches::module_name(pr.fs), patches::module_name(pr.ldr), patches::module_name(pr.es),
        gaps,
        files.empty() ? std::string("none") : files);
}

std::string caches_section(const Caches& c)
{
    if (c.textures < 0 && c.atlas_resets < 0 && c.icon_files < 0) return "";
    std::string out = "=== caches ===\n";
    out += c.textures < 0 ? std::string("textures    : not counted\n")
                          : std::format("textures    : {} kept, {}\n", c.textures, bytes(c.texture_bytes));
    out += c.atlas_resets < 0 ? std::string("glyph atlas : unknown\n")
                              : std::format("glyph atlas : {} reset(s)\n", c.atlas_resets);
    out += c.icon_files < 0 ? std::string("icon folder : not given by the app\n")
                            : std::format("icon folder : {} file(s), {}\n", c.icon_files, bytes(c.icon_bytes));
    return out + "\n";
}

}   // namespace diagnostic
