// partial_restore — what a partial restore of a backup is made of: one item per
// thing the backup holds (a setting, a table, a list), each with the value the
// device has now and the one the backup has, and the choice of which ones to
// write back. Plain C++ (no UI, no libnx) so the host tests can run it; the
// screen that shows it is action/partial_restore_flow, and reading the device
// and writing it back stay the app's. Shared by every Boréale app that keeps
// backups: the app lists its items, the kit asks which to restore.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace partial_restore
{

// One thing a backup holds.
struct Item
{
    std::string id;      // stable, for the app's write step ("level", "days"…)
    std::string label;   // what the parent reads ("Restriction level")
    std::string now;     // the value the device holds, as it is shown
    std::string then;    // the value the backup holds, as it is shown
    bool        known      = true;   // `now` could be read: false counts as different
    bool        restorable = true;   // false: shown, never written (see `note`)
    std::string note;                // why it is not restored, for the screen

    // Different from the device's, or not known to be the same.
    bool differs() const { return !known || now != then; }
    // What a restore can write: it differs and the app writes it.
    bool writable() const { return restorable && differs(); }
};

// The items of one backup and the choice of which to restore. Starts with every
// writable item chosen: the plain restore, as it was before the choice.
class Plan
{
  public:
    Plan() = default;
    explicit Plan(std::vector<Item> items);

    const std::vector<Item>& items() const { return list; }
    size_t                   size() const { return list.size(); }

    // Chosen: writable and ticked. An item that is not writable is never chosen.
    bool chosen(size_t index) const;
    // Flips a writable item; false (nothing changed) for another or an index
    // out of range.
    bool toggle(size_t index);
    void choose_all();
    void choose_none();

    // Items that differ / are already the same / differ but are not written.
    size_t differing() const;
    size_t same() const;
    size_t not_restorable() const;
    // Writable items, and how many of them are chosen.
    size_t writable() const;
    size_t chosen_count() const;
    // Nothing the backup would change: no item is writable.
    bool nothing_to_write() const { return writable() == 0; }
    // Every writable item is chosen / none is.
    bool all_chosen() const { return writable() > 0 && chosen_count() == writable(); }

    // The ids to write, in the order of the items.
    std::vector<std::string> chosen_ids() const;

  private:
    std::vector<Item> list;
    std::vector<bool> ticked;
};

// One line per item for a list: "label", and its detail "now → then" (a value
// the device does not report is shown as `unknown`), "already the same" for an
// item that does not differ is left to the caller's text, `same_text`.
std::string detail(const Item& item, const std::string& unknown, const std::string& same_text);

}   // namespace partial_restore
