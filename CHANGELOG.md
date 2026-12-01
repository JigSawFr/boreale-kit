# Changelog

## 0.6.0 (2026-12-01)

### 🚀 Features

* **diagnostics:** attach the newest crash file to the report (boreale-kit#42)
* **settings:** default visual effects to full (boreale-kit#43)
* **festive:** snow and a sleigh over the firs (boreale-kit#44)
* **festive:** more flights and falling gifts on 24 and 25 December (boreale-kit#45)
* **festive:** snow on the firs and twinkling stars on dark screens (boreale-kit#46)
* **festive:** a Seasonal decor setting (boreale-kit#47)
* **festive:** Halloween and Lunar New Year decor (boreale-kit#48)

### 🐞 Bug Fixes

* **ui:** show the app name in the What's new title (boreale-kit#41)

## 0.5.0 (2026-11-30)

### 🚀 Features

* **sysmodule:** install, update with a rollback and remove an app's sysmodules (boreale-kit#21)
* **sysmodule:** the update flow of a resident sysmodule, with a rollback (boreale-kit#22)
* **bell:** the registry file carries the app's publish setting (boreale-kit#23)
* **sysmodule:** the console's process control for a sysmodule, with its simulator (boreale-kit#24)
* **agent:** the shared agent's screen and flow, for any Boréale app that carries it (boreale-kit#25)
* **link:** the broker settings screen, for any Boréale app (boreale-kit#26)
* **agent:** the agent flow takes an app's own way to make it leave and to see it answer (boreale-kit#27)
* **agent:** take the agent from boreale-link's latest release (boreale-kit#29)
* **ui:** Christmas garland and firs drawn over the screens (boreale-kit#38)

### 🐞 Bug Fixes

* **agent:** the no-answer text is a reason, not a sentence (boreale-kit#28)
* **link:** turn TLS on when the broker port is set to 8883 (boreale-kit#30)

### 🧰 Other

* **github:** new pull request template layout (boreale-kit#31)
* **aurore:** bump submodule to v1.2.0 (boreale-kit#32)
* **deps:** bump aurore to v1.2.1 and rename make_help_tab to make_dev_tab (boreale-kit#36)
* **deps:** point submodules at boreale-link v0.1.0 and Aurore v1.3.0 (boreale-kit#39)

## 0.4.0 (2026-11-13)

### 🚀 Features

* **action:** the registry of the Boréale apps, the shared bell and the shared look, which the apps had twice (boreale-kit#12)
* **update:** keep the app's entry in sphaira's GitHub menu (boreale-kit#14)
* **http:** ask for compressed answers when they are kept in memory: several times fewer bytes for a JSON, files and ranges left as they are (boreale-kit#19)

### 🐞 Bug Fixes

* **crypto:** one OK button and translated texts for the encryption screens (boreale-kit#13)

### 🔧 Build

* **ci:** fail when `library/aurore` points at a commit that is no release tag (boreale-kit#15)

## 0.3.0 (2026-11-06)

### 🚀 Features

* **kit:** the screens and flows PlayShelf and PlayGuard had twice, now shared: `ui/`, `view/`, `activity/` and `action/` (update, rollback, cleanup, crypto, dev builds, support, upload, diagnostic, changelog, what's new, funding, release notes, error hints), with `ui::app_hooks` and `rollback_flow::hooks()` for what differs per app (boreale-kit#10)
* **kit:** `kit_text.hpp` and `kit_settings.hpp`, the string helper and the `Settings` base struct, plus the kit string catalogs in 15 languages, overridable per app under `<app id>/kit/<key>` (boreale-kit#10)

### 🔧 Build

* **ci:** `tools/check_resources.py` checks the catalogs and runs in CI (boreale-kit#10)

## 0.2.0 (2026-11-06)

### 🚀 Features

* **sim:** let an app give the simulated user clock, `sim_local_time_set_now()` (boreale-kit#8)

## 0.1.0 (2026-11-06)

First release: the foundations of the kit.

### 🚀 Features

* **kit:** `util/`, `core/` and `sim/` with their host tests, taken from PlayShelf and PlayGuard (the superset of the two), and `kit_app.hpp`, the contract with the app (boreale-kit#4)

### 🔧 Build

* **ci:** the repository's tests, CI, layer rules and release-please (boreale-kit#3)
