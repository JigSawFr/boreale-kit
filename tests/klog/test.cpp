// Host tests for source/util/klog: a line goes to the journal with its level
// and module, a refused level is not even formatted, and a URL is shown
// without its query, its fragment or its credentials.
#include "check.h"

#include <string>

#include "util/klog.hpp"

namespace sl = session_log;

static int s_formatted = 0;
static std::string s_seen;
static void capture(char level, const char* module, const std::string& text, std::time_t, int)
{
    s_seen += std::string(1, level) + " " + module + " " + text + "\n";
}

struct Probe
{
};
template <> struct std::formatter<Probe> : std::formatter<int>
{
    auto format(const Probe&, std::format_context& ctx) const
    {
        s_formatted++;
        return std::formatter<int>::format(1, ctx);
    }
};

int main()
{
    CHECK(klog::url_label("https://api.example.org/v1/items?token=secret#x") == "api.example.org/v1/items");
    CHECK(klog::url_label("https://user:pw@example.org/a") == "example.org/a");
    CHECK(klog::url_label("example.org") == "example.org");

    klog::debug("net", "no sink {}", Probe{});
    CHECK(s_formatted == 0 && !klog::enabled(sl::ERROR));   // nothing installed: nothing formatted

    klog::install(capture, sl::INFO);
    klog::debug("net", "refused {}", Probe{});
    klog::verbose("net", "refused {}", Probe{});
    CHECK(s_formatted == 0 && s_seen.empty());   // under the threshold: not formatted
    klog::info("net", "kept {}", 1);
    CHECK(s_seen == "I net kept 1\n");

    klog::install(capture, sl::VERBOSE);
    klog::debug("net", "seen {}", Probe{});
    klog::verbose("ipc", "deep {}", 2);
    klog::warn("ui", "w");
    klog::error("ui", "e");
    CHECK(s_formatted == 1);
    CHECK(s_seen == "I net kept 1\nD net seen 1\nV ipc deep 2\nW ui w\nE ui e\n");

    klog::install(nullptr, sl::VERBOSE);
    CHECK(!klog::enabled(sl::ERROR));
    return CHECK_DONE("klog assertions passed");
}
