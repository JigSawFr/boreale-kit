// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#include "util/partial_restore.hpp"

#include <algorithm>
#include <utility>

#include "util/klog.hpp"

namespace partial_restore
{

Plan::Plan(std::vector<Item> items) : list(std::move(items)), ticked(list.size(), false)
{
    for (size_t i = 0; i < list.size(); i++) ticked[i] = list[i].writable();
    klog::debug("restore", "plan of {} item(s): {} differ, {} writable", list.size(), differing(), writable());
    for (const Item& it : list)
        klog::verbose("restore", "item '{}': device '{}'{}, backup '{}', {}{}", it.id, it.now, it.known ? "" : " (unknown)", it.then,
                      it.differs() ? "differs" : "same", it.restorable ? "" : ", not restored");
}

bool Plan::chosen(size_t index) const
{
    return index < list.size() && list[index].writable() && ticked[index];
}

bool Plan::toggle(size_t index)
{
    if (index >= list.size() || !list[index].writable()) return false;
    ticked[index] = !ticked[index];
    klog::verbose("restore", "item '{}' {}", list[index].id, ticked[index] ? "chosen" : "left out");
    return true;
}

void Plan::choose_all()
{
    for (size_t i = 0; i < list.size(); i++) ticked[i] = list[i].writable();
    klog::debug("restore", "every writable item chosen ({})", chosen_count());
}

void Plan::choose_none()
{
    std::fill(ticked.begin(), ticked.end(), false);
    klog::debug("restore", "no item chosen");
}

size_t Plan::differing() const
{
    return (size_t)std::count_if(list.begin(), list.end(), [](const Item& i) { return i.differs(); });
}

size_t Plan::same() const
{
    return list.size() - differing();
}

size_t Plan::not_restorable() const
{
    return (size_t)std::count_if(list.begin(), list.end(), [](const Item& i) { return i.differs() && !i.restorable; });
}

size_t Plan::writable() const
{
    return (size_t)std::count_if(list.begin(), list.end(), [](const Item& i) { return i.writable(); });
}

size_t Plan::chosen_count() const
{
    size_t n = 0;
    for (size_t i = 0; i < list.size(); i++) n += chosen(i);
    return n;
}

std::vector<std::string> Plan::chosen_ids() const
{
    std::vector<std::string> ids;
    for (size_t i = 0; i < list.size(); i++)
        if (chosen(i)) ids.push_back(list[i].id);
    return ids;
}

std::string detail(const Item& item, const std::string& unknown, const std::string& same_text)
{
    if (!item.differs()) return same_text.empty() ? item.then : same_text;
    return (item.known ? item.now : unknown) + " → " + item.then;
}

}   // namespace partial_restore
