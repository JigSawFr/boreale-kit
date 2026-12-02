// Host tests for util/dev_presses.hpp: seven presses, at most 3 s apart.
#include "check.h"

#include "util/dev_presses.hpp"

int main()
{
    using dev_presses::Counter;
    {
        Counter c;
        int t = 1000000;
        for (int left = 6; left >= 1; --left) CHECK(c.press(t += 500000) == left);
        CHECK(c.press(t += 500000) == 0);          // the seventh unlocks
        CHECK(c.press(t += 500000) == 6);          // and the count starts over
    }
    {
        Counter c;   // a pause of more than 3 s starts again
        CHECK(c.press(1000000) == 6);
        CHECK(c.press(1500000) == 5);
        CHECK(c.press(1500000 + dev_presses::WINDOW_US + 1) == 6);
        CHECK(c.press(5000000) == 5);              // counting again from the restart
    }
    {
        Counter c;   // exactly the window apart keeps counting
        CHECK(c.press(0) == 6);
        CHECK(c.press(dev_presses::WINDOW_US) == 5);
    }
    {
        Counter c;   // reset
        c.press(1);
        c.press(2);
        c.reset();
        CHECK(c.press(3) == 6);
    }
    return CHECK_DONE("dev_presses assertions passed");
}
