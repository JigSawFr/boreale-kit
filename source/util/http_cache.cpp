// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "util/http_cache.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sys/stat.h>

#include <aurore/extern/nlohmann/json.hpp>

#include "util/json_util.hpp"
#include "util/klog.hpp"
#include "util/paths.hpp"

namespace http_cache
{

namespace
{
using nlohmann::json;

// FNV-1a, 64 bits: a file name, nothing to protect.
uint64_t fnv1a(const std::string& s, uint64_t h = 14695981039346656037ull)
{
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

// The oldest files of `dir` beyond MAX_FILES - 1 (room for the one about to be written).
void prune(const std::string& dir, const std::string& keep)
{
    std::vector<std::pair<time_t, std::string>> files;
    for (const std::string& name : paths::list_files(dir, ".json")) {
        struct stat st{};
        if (stat((dir + "/" + name).c_str(), &st) != 0) continue;
        files.emplace_back(st.st_mtime, name);
    }
    if (files.size() < MAX_FILES) return;
    std::sort(files.begin(), files.end());
    size_t excess = files.size() - (MAX_FILES - 1);
    for (const auto& [mtime, name] : files) {
        if (!excess) break;
        if (name == keep) continue;
        std::remove((dir + "/" + name).c_str());
        klog::debug("http-cache", "dropped {} (the {} files kept at most)", name, MAX_FILES);
        excess--;
    }
}
}   // namespace

std::string file_name(const std::string& url, bool signed_in)
{
    static const char hex[] = "0123456789abcdef";
    uint64_t h = fnv1a(url);
    h = fnv1a(signed_in ? "|signed-in" : "|anonymous", h);
    std::string out(16, '0');
    for (int i = 15; i >= 0; i--, h >>= 4)
        out[(size_t)i] = hex[h & 0xf];
    return out + ".json";
}

std::string encode(const Entry& entry)
{
    const json j = { { "schema", SCHEMA }, { "url", entry.url }, { "signed_in", entry.signed_in },
                     { "etag", entry.etag }, { "body", entry.body } };
    return j.dump() + "\n";
}

Load decode(const std::string& text, Entry* out)
{
    json j;
    if (!json_util::parse(text, &j) || !j.is_object()) return Load::Absent;
    if (json_util::newer_schema(j, SCHEMA)) return Load::Newer;
    Entry e;
    e.url = json_util::string_at(j, "url");
    e.signed_in = json_util::flag_at(j, "signed_in");
    e.etag = json_util::string_at(j, "etag");
    e.body = json_util::string_at(j, "body");
    if (e.url.empty() || e.etag.empty() || e.body.empty()) return Load::Absent;
    if (out) *out = std::move(e);
    return Load::Ok;
}

bool has_authorization(const http::Headers& headers)
{
    for (const std::string& h : headers) {
        if (h.size() < 14) continue;
        std::string name = h.substr(0, 14);
        for (char& c : name)
            c = (char)std::tolower((unsigned char)c);
        if (name == "authorization:") return true;
    }
    return false;
}

http::Headers with_condition(const http::Headers& headers, const Entry* entry)
{
    http::Headers out = headers;
    if (entry && !entry->etag.empty() && !entry->body.empty()) out.push_back("If-None-Match: " + entry->etag);
    return out;
}

http::Result<http::Reply> get_in(const std::string& dir, const std::string& url, size_t max_bytes, long timeout_s,
                                 const http::Headers& headers, bool* from_cache)
{
    if (from_cache) *from_cache = false;
    const bool        signed_in = has_authorization(headers);
    const std::string name = file_name(url, signed_in);
    const std::string path = dir + "/" + name;
    const std::string label = klog::enabled(session_log::DEBUG) ? klog::url_label(url) : std::string();

    Entry       kept;
    Load        load = Load::Absent;
    std::string text;
    if (paths::read_file(path, text)) load = decode(text, &kept);
    if (load == Load::Ok && (kept.url != url || kept.signed_in != signed_in || kept.body.size() > max_bytes)) load = Load::Absent;
    const bool conditional = load == Load::Ok;
    klog::verbose("http-cache", "{}: {}{}", label, conditional ? "asking with If-None-Match " + kept.etag : std::string("nothing kept"),
                  load == Load::Newer ? " (the kept file is from a later version, left alone)" : "");

    auto got = http::get(url, max_bytes, timeout_s, with_condition(headers, conditional ? &kept : nullptr));
    if (!got) return got;

    if (got->status == 304) {
        if (!conditional) {
            klog::warn("http-cache", "{}: HTTP 304 without a request for it", label);
            return std::unexpected(http::Failure{ "unexpected HTTP 304", 304 });
        }
        klog::debug("http-cache", "{}: 304, the kept answer stands ({} B, ETag {})", label, kept.body.size(), kept.etag);
        http::Reply r;
        r.status = 200;
        r.body = std::move(kept.body);
        r.etag = std::move(kept.etag);
        if (from_cache) *from_cache = true;
        return r;
    }

    // A 200 (or another success) with an ETag is kept for the next request.
    if (got->etag.empty() || got->body.empty() || got->body.size() > MAX_BODY) {
        klog::debug("http-cache", "{}: HTTP {}, {} B, not kept ({})", label, got->status, got->body.size(),
                    got->etag.empty() ? "no ETag" : got->body.empty() ? "empty" : "over the size kept");
        if (load == Load::Ok) std::remove(path.c_str());   // what was kept is out of date
        return got;
    }
    if (load == Load::Newer) return got;   // never written over
    if (!paths::ensure_dir(dir)) {
        klog::warn("http-cache", "{}: cannot make {}", label, dir);
        return got;
    }
    prune(dir, name);
    Entry fresh;
    fresh.url = url;
    fresh.signed_in = signed_in;
    fresh.etag = got->etag;
    fresh.body = got->body;
    std::string error;
    if (paths::atomic_write(path, encode(fresh), &error))
        klog::debug("http-cache", "{}: HTTP {}, kept {} B with ETag {}", label, got->status, got->body.size(), got->etag);
    else
        klog::warn("http-cache", "{}: not kept: {}", label, error);
    return got;
}

http::Result<http::Reply> get(const std::string& url, size_t max_bytes, long timeout_s, const http::Headers& headers, bool* from_cache)
{
    return get_in(paths::cache_dir() + "/http", url, max_bytes, timeout_s, headers, from_cache);
}

}   // namespace http_cache
