// partial_restore: the items of a backup and the choice of which to restore.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include <string>
#include <vector>

#include "check.h"
#include "util/partial_restore.hpp"

using partial_restore::Item;
using partial_restore::Plan;

static std::vector<Item> sample()
{
    return {
        { "level", "Level", "Teen", "Child", true, true, "" },
        { "vr", "VR", "No", "No", true, true, "" },                                // same
        { "days", "Limits", "", "2 h", false, true, "" },                         // unknown: counts as different
        { "alarm", "Alarm", "On", "Off", true, false, "Needs advanced actions" },   // differs, not written
    };
}

static void test_defaults()
{
    const Plan p(sample());
    CHECK(p.size() == 4 && p.differing() == 3 && p.same() == 1 && p.not_restorable() == 1);
    CHECK(p.writable() == 2 && p.chosen_count() == 2 && p.all_chosen() && !p.nothing_to_write());
    CHECK(p.chosen(0) && !p.chosen(1) && p.chosen(2) && !p.chosen(3) && !p.chosen(9));
    const auto ids = p.chosen_ids();
    CHECK(ids.size() == 2 && ids[0] == "level" && ids[1] == "days");
}

static void test_toggle()
{
    Plan p(sample());
    CHECK(p.toggle(0) && !p.chosen(0) && p.chosen_count() == 1 && !p.all_chosen());
    CHECK(!p.toggle(1) && !p.toggle(3) && !p.toggle(42));   // same, not restorable, out of range
    CHECK(p.chosen_count() == 1);
    p.choose_none();
    CHECK(p.chosen_count() == 0 && p.chosen_ids().empty());
    p.choose_all();
    CHECK(p.chosen_count() == 2 && p.all_chosen());
    CHECK(p.toggle(0) && p.toggle(0) && p.chosen(0));
}

static void test_nothing()
{
    const Plan none;
    CHECK(none.size() == 0 && none.nothing_to_write() && !none.all_chosen() && none.chosen_ids().empty());
    const Plan same({ { "a", "A", "1", "1", true, true, "" } });
    CHECK(same.nothing_to_write() && same.differing() == 0 && same.same() == 1);
    const Plan only_refused({ { "a", "A", "1", "2", true, false, "no" } });
    CHECK(only_refused.nothing_to_write() && only_refused.differing() == 1 && only_refused.chosen_ids().empty());
}

static void test_detail()
{
    CHECK(partial_restore::detail({ "a", "A", "1", "2", true, true, "" }, "?", "same") == "1 → 2");
    CHECK(partial_restore::detail({ "a", "A", "", "2", false, true, "" }, "?", "same") == "? → 2");
    CHECK(partial_restore::detail({ "a", "A", "2", "2", true, true, "" }, "?", "same") == "same");
    CHECK(partial_restore::detail({ "a", "A", "2", "2", true, true, "" }, "?", "") == "2");
}

int main()
{
    test_defaults();
    test_toggle();
    test_nothing();
    test_detail();
    return CHECK_DONE("partial_restore tests passed");
}
