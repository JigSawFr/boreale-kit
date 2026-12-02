// Host tests for source/util/diagnostics_logic.cpp: the diagnostic report's
// sizes, the storage's name, the first line of a crash file and the game
// patches' line (nothing found; sigpatch files only; sys-patch at this boot;
// not at boot, its log stale, a pattern left unpatched).
#include "check.h"
#include <string>

#include "util/diagnostics_logic.hpp"

using namespace diagnostic;

static void test_bytes()
{
    CHECK(bytes(0) == "0 KiB" && bytes(1) == "1 KiB" && bytes(1024) == "1 KiB" && bytes(1025) == "2 KiB");
    CHECK(bytes((1ULL << 20) - 1) == "1024 KiB");
    CHECK(bytes(1ULL << 20) == "1.0 MiB" && bytes(327576371) == "312.4 MiB");
    CHECK(bytes(3ULL << 29) == "1.5 GiB" && bytes(UINT64_MAX).find(" GiB") != std::string::npos);
}

static void test_names()
{
    CHECK(std::string(storage_name(SysStorage_EmuMMC)) == "emuMMC");
    CHECK(std::string(storage_name(SysStorage_SysMMC)) == "sysMMC");
    CHECK(storage_name(SysStorage_Unknown) == nullptr);
    CHECK(first_line("Data abort at 0x1234\nmore\n") == "Data abort at 0x1234");
    CHECK(first_line("one line") == "one line" && first_line("").empty() && first_line("\nx").empty());
}

static void test_crash_section()
{
    // No crash file: no section.
    CHECK(crash_section("", "ignored").empty());
    // A file kept whole, with its backtrace.
    const std::string text = "2026-11-23 23:38:00  App 1.0.0: data abort\nbacktrace:\n  #0 0x1234\n";
    CHECK(crash_section("crash_20261123_233800.txt", text) == "=== last crash: crash_20261123_233800.txt ===\n" + text + "\n");
    // No final line end: one is added.
    CHECK(crash_section("c.txt", "abc") == "=== last crash: c.txt ===\nabc\n\n");
    // Unreadable file.
    CHECK(crash_section("c.txt", "") == "=== last crash: c.txt ===\n(cannot be read)\n\n");
    // Too long: cut, and the size left out is said.
    const std::string big(3000, 'x');
    const std::string cut = crash_section("c.txt", big, 1024);
    CHECK(cut.find(std::string(1024, 'x') + "\n") != std::string::npos);
    CHECK(cut.find(std::string(1025, 'x')) == std::string::npos);
    CHECK(cut.find("[cut: 2 KiB left out]") != std::string::npos);
}

static void test_patch_line()
{
    patches::Report r;
    CHECK(patch_line(r) == "none (issue: none; sys-patch installed=0 boot2=0 log=none; fs=missing ldr=missing es=missing; files=none)");
    r.files = { "es", "fs", "loader" };
    CHECK(patch_line(r) == "sigpatch files only (issue: none; sys-patch installed=0 boot2=0 log=none; fs=missing ldr=missing "
                           "es=missing; files=es,fs,loader)");

    // sys-patch, at this boot, every module patched.
    r = patches::Report();
    r.syspatch_installed = r.syspatch_at_boot = r.log_present = r.log_current = true;
    r.log_fw = "21.0.0";
    r.fs = r.ldr = r.es = patches::Module::SysPatch;
    CHECK(patch_line(r) == "sys-patch (issue: none; sys-patch installed=1 boot2=1 log=current fw=21.0.0 emummc=0 version=?; "
                           "fs=sys-patch ldr=sys-patch es=sys-patch; files=none)");
    // A pattern of this firmware left unpatched.
    r.log_emummc = true;
    r.log_version = "1.5.6";
    r.ldr = patches::Module::Partial;
    r.gaps = { "ldr:noacidsigchk_17.0.0+=Unpatched", "fs:nocntchk_19.0.0+=Unpatched" };
    CHECK(patch_line(r) == "sys-patch incomplete (issue: not patched; sys-patch installed=1 boot2=1 log=current fw=21.0.0 "
                           "emummc=1 version=1.5.6; fs=sys-patch ldr=partial es=sys-patch (not patched: "
                           "ldr:noacidsigchk_17.0.0+=Unpatched, fs:nocntchk_19.0.0+=Unpatched); files=none)");
    // Its log from another boot; not started at boot.
    r.log_current = false;
    CHECK(patch_line(r).find("sys-patch incomplete (issue: stale log;") == 0 && patch_line(r).find("log=stale fw=") != std::string::npos);
    r.syspatch_at_boot = false;
    CHECK(patch_line(r).find("(issue: not at boot; sys-patch installed=1 boot2=0") != std::string::npos);
}

static void test_caches_section()
{
    CHECK(caches_section(Caches{}).empty());   // nothing counted: no section
    Caches c;
    c.textures = 42; c.texture_bytes = 5ULL << 20; c.atlas_resets = 3; c.icon_files = 120; c.icon_bytes = 2048;
    CHECK(caches_section(c) == "=== caches ===\ntextures    : 42 kept, 5.0 MiB\nglyph atlas : 3 reset(s)\n"
                               "icon folder : 120 file(s), 2 KiB\n\n");
    Caches partial;   // the app gives no icon folder, the build no atlas counter
    partial.textures = 0;
    CHECK(caches_section(partial) == "=== caches ===\ntextures    : 0 kept, 0 KiB\nglyph atlas : unknown\n"
                                      "icon folder : not given by the app\n\n");
}

int main()
{
    test_caches_section();
    test_bytes();
    test_names();
    test_crash_section();
    test_patch_line();
    return CHECK_DONE("diagnostics_logic tests passed");
}
