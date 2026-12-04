// Copyright (C) 2026 JigSawFr, (C) 2026 Taylor.  GPLv3-or-later (see LICENSE).
#include "action/ntp_pick_flow.hpp"

#include <algorithm>

#include <aurore.hpp>
#include <aurore/cadran/ui/cadran_kit.hpp>

#include "kit_app.hpp"
#include "kit_settings.hpp"
#include "kit_text.hpp"
#include "ui/app_hooks.hpp"
#include "ui/ui.hpp"
#include "util/klog.hpp"
#include "util/ntp_servers.hpp"
#include "util/paths.hpp"

namespace ntp_pick
{
std::string current_server()
{
    const std::string& saved = kit_settings::get().ntp_server;
    return saved.empty() ? ntp::default_server_for_console() : saved;
}

std::string region_label(const std::string& id)
{
    return kit_text::str("clock/region_names/" + id);
}

// A server's icon in the pickers: its flag or globe from the Twemoji set of
// img/emoji/ (ntp::host_emoji()); a big provider's, or one whose picture the
// app lacks, a server.
std::string host_icon(const std::string& host)
{
    const std::string hex = ntp::host_emoji(host);
    if (hex.empty()) return "server";
    if (!paths::file_exists(std::string(AURORE_ASSET("img/emoji/")) + hex + ".png")) {
        klog::debug("ntp", "no picture for {} ({}): server icon", host, hex);
        return "server";
    }
    return "img/emoji/" + hex + ".png";
}

// A region's: its first server's (Europe's flag, the globe turned to the
// Americas…); the saved servers, the save icon.
std::string region_icon(const std::string& id)
{
    for (const auto& r : ntp::regions())
        if (id == r.id) return host_icon(r.hosts.front());
    return "save";
}

void choose(const std::string& host, const std::vector<std::string>& custom,
            std::function<void(const std::string&)> done)
{
    std::vector<std::string> ids, labels, icons;
    for (const auto& r : ntp::regions()) { ids.push_back(r.id); labels.push_back(region_label(r.id)); }
    if (!custom.empty()) { ids.push_back("custom"); labels.push_back(region_label("custom")); }
    for (const std::string& id : ids) icons.push_back(region_icon(id));
    int selected = (int)(std::find(ids.begin(), ids.end(), ntp::region_of(host)) - ids.begin());
    if (selected >= (int)ids.size()) selected = 0;
    klog::debug("ntp", "picker: {} regions ({} saved servers), current {} in {}", ids.size(), custom.size(), host, ids[selected]);
    ui::pick(kit_text::str("clock/region"), labels, selected, [host, ids, custom, done](int index) {
        if (index < 0 || index >= (int)ids.size()) {
            klog::warn("ntp", "picker: region {} out of range ({})", index, ids.size());
            return;
        }
        const std::string region = ids[index];
        std::vector<std::string> hosts;
        if (region == "custom") hosts = custom;
        else
            for (const auto& r : ntp::regions())
                if (region == r.id) hosts.assign(r.hosts.begin(), r.hosts.end());
        if (hosts.empty()) {
            klog::warn("ntp", "picker: region {} has no server", region);
            return;
        }
        klog::verbose("ntp", "picker: region {}, {} servers", region, hosts.size());
        int at = (int)(std::find(hosts.begin(), hosts.end(), host) - hosts.begin());
        if (at >= (int)hosts.size()) at = 0;
        std::vector<std::string> host_icons;
        for (const std::string& h : hosts) host_icons.push_back(host_icon(h));
        ui::pick(kit_text::str("clock/server"), hosts, at, [hosts, region, done](int i) {
            if (i < 0 || i >= (int)hosts.size()) {
                klog::warn("ntp", "picker: server {} out of range ({})", i, hosts.size());
                return;
            }
            klog::debug("ntp", "picker: {} ({})", hosts[i], region);
            if (done) done(hosts[i]);
        }, true, {}, host_icons);
    }, true, {}, icons);
}

void pick_server(std::function<void()> done)
{
    choose(current_server(), kit_settings::get().custom_servers, [done](const std::string& host) {
        klog::info("ntp", "time server set to {}", host);
        kit_settings::get().ntp_server = host;
        ui::save_config();
        follow_agent(host, done);
    });
}

void follow_agent(const std::string& host, std::function<void()> done)
{
    const auto& save = ui::app_hooks::get().save_agent_ntp;
    if (host.empty() || app::read_only() || !save) {
        klog::verbose("ntp", "agent follows {}: skipped ({})", host.empty() ? "(none)" : host,
                      host.empty() ? "no server" : app::read_only() ? "read-only" : "the app has no agent");
        return;
    }
    klog::debug("ntp", "agent follows {}: queued", host);
    ui::write_later("agent.conf", [save, host, done]() {
        bool changed = false;
        std::string error;
        if (!save(host, &changed, &error)) klog::warn("ntp", "agent.conf not updated: {}", error);
        else if (changed) klog::info("ntp", "agent time server set to {} (follows the app)", host);
        else klog::verbose("ntp", "agent already uses {}", host);
        if (done) aurore::sync(done);
    }, "agent.conf");
}
}   // namespace ntp_pick
