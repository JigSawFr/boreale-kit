// Host tests for source/util/log_config.cpp: the levels Preferences › Logs
// offers (debug and verbose only with developer mode), the effective level (an unknown
// name or a debug left from developer mode falls back to info), the
// rotation's limits clamped, and the level Aurore's Logger is given.
#include "check.h"

#include <string>
#include <vector>

#include "util/log_config.hpp"

namespace lc = log_config;
namespace sl = session_log;

int main()
{
    CHECK((lc::levels(false) == std::vector<std::string>{ "error", "warn", "info" }));
    CHECK((lc::levels(true) == std::vector<std::string>{ "error", "warn", "info", "debug", "verbose" }));

    CHECK(lc::effective_level("error", false) == "error");
    CHECK(lc::effective_level("info", true) == "info");
    CHECK(lc::effective_level("debug", true) == "debug");
    CHECK(lc::effective_level("debug", false) == "info");   // developer mode went off
    CHECK(lc::effective_level("DEBUG", true) == "debug");
    CHECK(lc::effective_level("warn", false) == "warn" && lc::effective_level("WARNING", false) == "warn");
    CHECK(lc::effective_level("verbose", true) == "verbose");
    CHECK(lc::effective_level("verbose", false) == "info");   // developer mode went off
    CHECK(lc::effective_level("", true) == "info" && lc::effective_level("loud", true) == "info");

    sl::Config cfg = lc::resolve("debug", true, 1024, 5);
    CHECK(cfg.level == sl::DEBUG && cfg.max_kb == 1024 && cfg.keep_files == 5);
    cfg = lc::resolve("verbose", true, 512, 3);
    CHECK(cfg.level == sl::VERBOSE);
    cfg = lc::resolve("warn", false, 512, 3);
    CHECK(cfg.level == sl::WARN);
    cfg = lc::resolve("verbose", false, 512, 3);
    CHECK(cfg.level == sl::INFO);
    cfg = lc::resolve("debug", false, 100, 0);
    CHECK(cfg.level == sl::INFO && cfg.max_kb == 256 && cfg.keep_files == 1);
    cfg = lc::resolve("error", false, 99999, 99);
    CHECK(cfg.level == sl::ERROR && cfg.max_kb == 2048 && cfg.keep_files == 10);
    cfg = lc::resolve("info", false, -5, -1);
    CHECK(cfg.max_kb == 256 && cfg.keep_files == 1);

    // Aurore's Logger: Info at least (the crash files' context), Debug or Verbose on demand.
    CHECK(lc::logger_level(lc::resolve("error", false, 512, 3)) == sl::INFO);
    CHECK(lc::logger_level(lc::resolve("info", false, 512, 3)) == sl::INFO);
    CHECK(lc::logger_level(lc::resolve("debug", true, 512, 3)) == sl::DEBUG);
    CHECK(lc::logger_level(lc::resolve("warn", false, 512, 3)) == sl::INFO);
    CHECK(lc::logger_level(lc::resolve("debug", false, 512, 3)) == sl::INFO);
    CHECK(lc::logger_level(lc::resolve("verbose", true, 512, 3)) == sl::VERBOSE);
    CHECK(lc::logger_level(lc::resolve("verbose", false, 512, 3)) == sl::INFO);
    return CHECK_DONE("log_config assertions passed");
}
