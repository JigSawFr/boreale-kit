// Host tests for source/util/http_cache.cpp: the file of a kept answer (name,
// schema, damaged and newer files), the conditional request (If-None-Match
// sent only when an answer is kept for that url and sign-in), a 304 giving the
// kept body as a 200, a 200 kept with its ETag, an answer without one not
// kept, and the folder's bound. http::get is scripted.
#include "check.h"

#include <cstdio>
#include <deque>
#include <string>
#include <vector>

#include "temp_dir.hpp"
#include "util/http.hpp"
#include "util/http_cache.hpp"
#include "util/paths.hpp"

namespace
{
struct Call
{
    std::string url;
    http::Headers headers;
};
std::vector<Call>                   s_calls;
std::deque<http::Result<http::Reply>> s_answers;
}   // namespace

namespace http
{
Result<Reply> get(const std::string& url, size_t, long, const Headers& headers)
{
    s_calls.push_back({ url, headers });
    if (s_answers.empty()) return std::unexpected(Failure{ "nothing scripted" });
    auto a = std::move(s_answers.front());
    s_answers.pop_front();
    return a;
}
}   // namespace http

static http::Reply reply(long status, const std::string& body, const std::string& etag)
{
    http::Reply r;
    r.status = status;
    r.body = body;
    r.etag = etag;
    return r;
}

static bool has(const http::Headers& h, const std::string& line)
{
    for (const auto& x : h)
        if (x == line) return true;
    return false;
}

static void test_file()
{
    CHECK(http_cache::file_name("https://a/x", false) == http_cache::file_name("https://a/x", false));
    CHECK(http_cache::file_name("https://a/x", false) != http_cache::file_name("https://a/x", true));   // signed in: its own file
    CHECK(http_cache::file_name("https://a/x", false) != http_cache::file_name("https://a/y", false));
    CHECK(http_cache::file_name("https://a/x", false).size() == 16 + 5);

    http_cache::Entry e;
    e.url = "https://a/x";
    e.signed_in = true;
    e.etag = "W/\"abc\"";
    e.body = "{\"k\": \"é\\\"\"}";
    http_cache::Entry back;
    CHECK(http_cache::decode(http_cache::encode(e), &back) == http_cache::Load::Ok);
    CHECK(back.url == e.url && back.signed_in && back.etag == e.etag && back.body == e.body);

    CHECK(http_cache::decode("not json", &back) == http_cache::Load::Absent);
    CHECK(http_cache::decode("{\"schema\": 1, \"url\": \"u\", \"etag\": \"\\\"a\\\"\"}", &back) == http_cache::Load::Absent);   // no body
    CHECK(http_cache::decode("{\"schema\": 2, \"url\": \"u\", \"etag\": \"x\", \"body\": \"b\"}", &back) == http_cache::Load::Newer);
    // An unknown key is skipped.
    CHECK(http_cache::decode("{\"schema\": 1, \"url\": \"u\", \"etag\": \"\\\"a\\\"\", \"body\": \"b\", \"later\": [1]}", &back) ==
          http_cache::Load::Ok);
}

static void test_headers()
{
    CHECK(http_cache::has_authorization({ "Accept: x", "authorization: Bearer t" }));
    CHECK(!http_cache::has_authorization({ "Accept: x" }));
    http_cache::Entry e;
    CHECK(http_cache::with_condition({ "A: b" }, &e).size() == 1);   // nothing kept: nothing added
    e.etag = "\"v1\"";
    e.body = "b";
    const auto h = http_cache::with_condition({ "A: b" }, &e);
    REQUIRE(h.size() == 2);
    CHECK(h[0] == "A: b" && h[1] == "If-None-Match: \"v1\"");
    CHECK(http_cache::with_condition({}, nullptr).empty());
}

static void test_flow()
{
    TempDir tmp("http_cache");
    const std::string dir = tmp.path() + "/http";
    const std::string url = "https://api.github.com/repos/o/r/releases";
    bool cached = true;

    // First: no file, plain GET; kept with its ETag.
    s_calls.clear();
    s_answers.push_back(reply(200, "[1]", "\"e1\""));
    auto got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[1]" && got->status == 200 && !cached);
    CHECK(s_calls.size() == 1 && !has(s_calls[0].headers, "If-None-Match: \"e1\""));
    CHECK(paths::file_exists(dir + "/" + http_cache::file_name(url, false)));

    // Second: asked with If-None-Match; 304 gives the kept body as a 200.
    s_calls.clear();
    s_answers.push_back(reply(304, "", ""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[1]" && got->status == 200 && cached && got->etag == "\"e1\"");
    REQUIRE(s_calls.size() == 1);
    CHECK(has(s_calls[0].headers, "Accept: x") && has(s_calls[0].headers, "If-None-Match: \"e1\""));

    // Signed in: another file, so no condition from the anonymous one.
    s_calls.clear();
    s_answers.push_back(reply(200, "[1, 2]", "\"e2\""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Authorization: Bearer t" }, &cached);
    REQUIRE(got.has_value());
    CHECK(!cached && s_calls.size() == 1 && !has(s_calls[0].headers, "If-None-Match: \"e1\""));

    // The answer changed: a 200 replaces what was kept.
    s_calls.clear();
    s_answers.push_back(reply(200, "[3]", "\"e3\""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[3]" && !cached);
    s_answers.push_back(reply(304, "", ""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[3]" && cached);

    // A failure goes through; what was kept stays for the next try.
    s_answers.push_back(std::unexpected(http::Failure{ "HTTP 403", 403 }));
    auto failed = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    CHECK(!failed && failed.error().status == 403 && !cached);
    s_calls.clear();
    s_answers.push_back(reply(304, "", ""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    CHECK(got.has_value() && got->body == "[3]" && cached);

    // An answer without an ETag: not kept, and the stale file goes.
    s_answers.push_back(reply(200, "[4]", ""));
    got = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[4]");
    CHECK(!paths::file_exists(dir + "/" + http_cache::file_name(url, false)));

    // A 304 nobody asked for is an error, not an empty body.
    s_answers.push_back(reply(304, "", ""));
    failed = http_cache::get_in(dir, url, 1024, 10, { "Accept: x" }, &cached);
    CHECK(!failed && failed.error().status == 304);

    // Too large to keep.
    s_answers.push_back(reply(200, std::string(http_cache::MAX_BODY + 1, 'x'), "\"big\""));
    got = http_cache::get_in(dir, url, 4 * 1024 * 1024, 10, {}, &cached);
    REQUIRE(got.has_value());
    CHECK(!paths::file_exists(dir + "/" + http_cache::file_name(url, false)));
}

static void test_newer_file_left_alone()
{
    TempDir tmp("http_cache_newer");
    const std::string dir = tmp.path() + "/http";
    const std::string url = "https://api.github.com/repos/o/r/pulls";
    const std::string path = dir + "/" + http_cache::file_name(url, false);
    const std::string later = "{\"schema\": 9, \"url\": \"x\", \"etag\": \"\\\"z\\\"\", \"body\": \"later\", \"new\": true}\n";
    REQUIRE(paths::ensure_dir(dir));
    REQUIRE(paths::atomic_write(path, later));
    s_calls.clear();
    s_answers.push_back(reply(200, "[7]", "\"e7\""));
    bool cached = false;
    auto got = http_cache::get_in(dir, url, 1024, 10, {}, &cached);
    REQUIRE(got.has_value());
    CHECK(got->body == "[7]" && s_calls.size() == 1 && !has(s_calls[0].headers, "If-None-Match: \"z\""));
    std::string now;
    CHECK(paths::read_file(path, now) && now == later);   // not written over
}

static void test_bound()
{
    TempDir tmp("http_cache_bound");
    const std::string dir = tmp.path() + "/http";
    bool cached = false;
    for (size_t i = 0; i < http_cache::MAX_FILES + 10; i++) {
        s_answers.push_back(reply(200, "b", "\"e\""));
        auto got = http_cache::get_in(dir, "https://api.github.com/x/" + std::to_string(i), 1024, 10, {}, &cached);
        CHECK(got.has_value());
    }
    CHECK(paths::list_files(dir, ".json").size() <= http_cache::MAX_FILES);
    CHECK(paths::list_files(dir, ".json").size() >= http_cache::MAX_FILES - 1);
}

int main()
{
    test_file();
    test_headers();
    test_flow();
    test_newer_file_left_alone();
    test_bound();
    return CHECK_DONE("http_cache file, conditional request, 304, kept answers and bound tests passed");
}
