// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "action/log_settings_flow.hpp"

#include <aurore.hpp>
#include <chrono>
#include <ctime>
#include <string>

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

// Aurore's lines for the journal (Logger::addSink): the token lasts as long
// as the sink, and apply() replaces it when the level changes.
aurore::HookToken s_sink;

char level_letter(aurore::LogLevel level)
{
    switch (level) {
        case aurore::LogLevel::LOG_ERROR:   return 'E';
        case aurore::LogLevel::LOG_WARNING: return 'W';
        case aurore::LogLevel::LOG_INFO:    return 'I';
        case aurore::LogLevel::LOG_DEBUG:   return 'D';
        case aurore::LogLevel::LOG_VERBOSE: return 'V';
    }
    return 'I';
}

// The line without its "module: " (the journal puts the module in a column
// of its own); a line with no module, or one that does not carry it, as is.
std::string without_module(const std::string& line, const std::string& module)
{
    if (module.empty()) return line;
    const std::string marker = module + ": ";
    const size_t at = line.find(marker);
    return at == std::string::npos ? line : line.substr(at + marker.size());
}

void from_logger(aurore::Logger::TimePoint when, aurore::LogLevel level, const std::string& module, const std::string& line)
{
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(when.time_since_epoch()).count();
    // Not a line of the logger's: this sink must not log (it would be called again).
    session_log::add((std::time_t)(ms / 1000), (int)(ms % 1000), level_letter(level), module, without_module(line, module));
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
    const aurore::LogLevel level = wanted == session_log::VERBOSE ? aurore::LogLevel::LOG_VERBOSE
                                   : wanted == session_log::DEBUG ? aurore::LogLevel::LOG_DEBUG
                                                                  : aurore::LogLevel::LOG_INFO;
    aurore::Logger::setLogLevel(level);
    // Aurore's own lines reach the journal through a sink of their own: it
    // takes the journal's level whatever the output's is, and every module.
    // The sink replaced here is unplugged by its token before the new one is
    // plugged, so a line is never written twice.
    s_sink.reset();
    s_sink = aurore::Logger::addSink("journal", { level, {} }, from_logger);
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
