// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "action/log_settings_flow.hpp"

#include <aurore.hpp>

#include "kit_app.hpp"
#include "kit_settings.hpp"
#include "util/klog.hpp"
#include "util/log_config.hpp"
#include "util/session_log.hpp"

namespace log_settings_flow
{

namespace
{
void to_journal(char level, const char* module, const std::string& text, std::time_t t, int ms)
{
    session_log::add(t, ms, level, module, text);
}
}   // namespace

void apply()
{
    auto& cfg = kit_settings::get();
    cfg.log_level = log_config::effective_level(cfg.log_level, app::dev_mode());
    const session_log::Config log = log_config::resolve(cfg.log_level, app::dev_mode(), cfg.log_max_kb, cfg.log_keep_files);
    cfg.log_max_kb = (int)log.max_kb;
    cfg.log_keep_files = (int)log.keep_files;
    session_log::configure(log);
    // Aurore refuses a debug or verbose line before formatting it: under the
    // threshold those calls cost a comparison.
    const int wanted = log_config::logger_level(log);
    // The kit's own lines (util/klog.hpp) take the same threshold.
    klog::install(to_journal, wanted);
    aurore::Logger::setLogLevel(wanted == session_log::VERBOSE ? aurore::LogLevel::LOG_VERBOSE
                                : wanted == session_log::DEBUG ? aurore::LogLevel::LOG_DEBUG
                                                               : aurore::LogLevel::LOG_INFO);
}

std::vector<std::string> levels()
{
    return log_config::levels(app::dev_mode());
}

std::string level()
{
    return log_config::effective_level(kit_settings::get().log_level, app::dev_mode());
}

}   // namespace log_settings_flow
