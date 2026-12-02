// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "util/log_config.hpp"

#include <algorithm>

#include <bl_log.h>

namespace log_config
{

std::vector<std::string> levels(bool dev_mode)
{
    std::vector<std::string> out = { "error", "warn", "info" };
    if (dev_mode) {
        out.push_back("debug");
        out.push_back("verbose");
    }
    return out;
}

std::string effective_level(const std::string& saved, bool dev_mode)
{
    BlLogLevel lv;
    if (!bl_log_level_parse(saved.c_str(), &lv)) return "info";
    const std::string name = bl_log_level_name(lv);
    return std::ranges::contains(levels(dev_mode), name) ? name : "info";
}

session_log::Config resolve(const std::string& level, bool dev_mode, int max_kb, int keep_files)
{
    session_log::Config cfg;
    BlLogLevel lv = BL_LOG_INFO;
    bl_log_level_parse(effective_level(level, dev_mode).c_str(), &lv);
    cfg.level = (int)lv;
    cfg.max_kb = bl_log_clamp_kb(max_kb < 0 ? 0 : (uint32_t)max_kb);
    cfg.keep_files = bl_log_clamp_keep(keep_files < 0 ? 0 : (uint32_t)keep_files);
    return cfg;
}

int logger_level(const session_log::Config& cfg)
{
    return cfg.level >= session_log::VERBOSE ? session_log::VERBOSE
           : cfg.level >= session_log::DEBUG ? session_log::DEBUG
                                             : session_log::INFO;
}

}   // namespace log_config
