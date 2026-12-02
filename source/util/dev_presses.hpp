// dev_presses — the hidden way to developer mode: seven presses of Ⓨ on the
// version line of About, each at most 3 seconds after the one before. Pure
// counting, the clock given by the caller.
// Copyright (C) 2026 JigSawFr.  GPLv3-or-later (see LICENSE).
#pragma once

#include <cstdint>

namespace dev_presses
{

inline constexpr int     NEEDED    = 7;
inline constexpr int64_t WINDOW_US = 3000000;

class Counter
{
  public:
    // A press at `now_us` (a monotonic clock, microseconds): how many more
    // are needed; 0 when this one was the last (the count starts over).
    int press(int64_t now_us)
    {
        if (this->count == 0 || now_us - this->last > WINDOW_US) this->count = 0;
        this->last = now_us;
        if (++this->count >= NEEDED) {
            this->count = 0;
            return 0;
        }
        return NEEDED - this->count;
    }
    // After a pause or a screen change.
    void reset() { this->count = 0; }

  private:
    int     count = 0;
    int64_t last  = 0;
};

}   // namespace dev_presses
