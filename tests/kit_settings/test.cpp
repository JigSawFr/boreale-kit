// Host tests for source/kit_settings.hpp: a fresh install's look has the
// visual effects "full", the rest of Aurore's defaults, and a value the app
// sets afterwards (a saved "auto") is left as it is.
#include "check.h"

#include "kit_settings.hpp"

int main()
{
    const kit_settings::Settings fresh;
    CHECK(fresh.look.effects == "full");
    CHECK(fresh.look.text_size == "auto" && fresh.look.density == "auto" && fresh.look.rail == "auto");
    CHECK(fresh.look.language == "system" && fresh.look.theme == "dark" && fresh.look.glow);

    kit_settings::Settings saved;
    saved.look.effects = "auto";   // what an existing config.json holds
    CHECK(saved.look.effects == "auto");
    CHECK(kit_settings::default_look().effects == "full");
    return CHECK_DONE("kit_settings assertions passed");
}
