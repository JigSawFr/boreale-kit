// partial_restore_flow — the screen of a partial restore, the same in every
// Boréale app: the items a backup holds, each with its mark and what it would
// change ("now → backup"), the choice of which to write back, then one
// confirmation that names them. What the items are and how each is written
// stay the app's (util/partial_restore.hpp); this only asks which.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "util/partial_restore.hpp"

namespace partial_restore_flow
{

struct Request
{
    std::string                        title;   // the list's title; "" for the kit's
    std::vector<partial_restore::Item> items;
    // After the confirmation: the ids of the chosen items, in the items' order.
    std::function<void(const std::vector<std::string>&)> apply;
    // When the device already holds everything (no writable item): the app
    // says it its own way (a missing forwarder to put back, say). Empty: the
    // kit's dialog.
    std::function<void()> nothing_to_write;
};

// Shows the list. Never writes by itself: `apply` does, once confirmed.
void run(Request request);

}   // namespace partial_restore_flow
