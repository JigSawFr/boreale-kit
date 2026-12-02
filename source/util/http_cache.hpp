// http_cache — conditional GETs: the answer kept on the SD card with its ETag,
// asked again with If-None-Match, a 304 taken for "still this one". GitHub
// does not count a 304 against its rate limit (60 requests an hour without a
// token), and the answer's bytes stay off the wire. Plain C++ over http::get,
// so the host tests can script the answers (tests/http_cache).
//
// One file per URL under cache/http/ (paths::cache_dir()): schema, the URL,
// whether the request was signed in (a token sees what another does not),
// the ETag and the body. A cache: data_cleanup::cache empties it, a damaged
// or newer-schema file is read as absent (a newer one is never written
// over), and the folder keeps at most MAX_FILES files, the oldest dropped.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "util/http.hpp"

namespace http_cache
{

// cache/http/<key>.json's "schema".
constexpr int SCHEMA = 1;

// An answer larger than this is not kept (the next request is a plain GET).
constexpr size_t MAX_BODY = 1024 * 1024;

// The files kept; past it the oldest go (by modification time) when a new one is written.
constexpr size_t MAX_FILES = 48;

struct Entry
{
    std::string url;
    bool        signed_in = false;
    std::string etag;
    std::string body;
};

// The file name for `url` as asked `signed_in` (an Authorization header):
// "<16 hex digits>.json", from a hash of both, never of a token.
std::string file_name(const std::string& url, bool signed_in);

std::string encode(const Entry& entry);

enum class Load
{
    Ok,       // `out` filled
    Absent,   // not there, damaged, or not for this url
    Newer,    // a later version wrote it: used as absent, never written over
};
Load decode(const std::string& json, Entry* out);

// Whether a request carries an "Authorization:" header (the name in any case).
bool has_authorization(const http::Headers& headers);

// `headers` and, when `entry` holds an ETag and a body, "If-None-Match: <etag>".
http::Headers with_condition(const http::Headers& headers, const Entry* entry);

// http::get() with the conditional request: a 304 gives the kept body as a
// 200 (`*from_cache` true when set); anything else is the answer as http::get
// gives it, kept when it carries an ETag. `dir` is where the files go
// (get(): paths::cache_dir() + "/http").
[[nodiscard]] http::Result<http::Reply> get_in(const std::string& dir, const std::string& url, size_t max_bytes, long timeout_s,
                                               const http::Headers& headers, bool* from_cache = nullptr);
[[nodiscard]] http::Result<http::Reply> get(const std::string& url, size_t max_bytes = 64 * 1024, long timeout_s = 10,
                                            const http::Headers& headers = {}, bool* from_cache = nullptr);

}   // namespace http_cache
