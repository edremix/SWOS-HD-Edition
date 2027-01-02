# SWOS HD Edition 1.0.7 — RecompLauncher direct-to-game metadata

- Declares that RecompLauncher Play opens the game directly. The existing `--play` entry point already bypasses the standalone launcher window and starts SWOS.
- No changes to the game, settings, saves, runtime, or gameplay.
- Ships a complete ROM-free Windows x64 portable ZIP. Supply your own original World Xbox 360 LIVE package at setup.

See [RecompLauncher setup](docs/RECOMPLAUNCHER.md).

# SWOS HD Edition 1.0.6 — Recomp Achievements identity

- Corrects the native achievement bridge to report RecompLauncher game key `swos-hd-edition` and release version `1.0.6`.
- Keeps the twelve original Xbox 360 achievement definitions and conditions sourced from the player's own supported game copy.
- Ships a complete ROM-free Windows x64 portable ZIP. Supply your own original World Xbox 360 LIVE package at setup.
- Public native achievement-list registration and service review remain pending; this release does not claim the generic placeholders have been replaced.

See [achievement notes](docs/ACHIEVEMENTS.md) and [validation status](docs/ACHIEVEMENTS-VALIDATION.json).

# SWOS HD Edition 1.0.5 — Redesigned launcher and saved settings

- New dark SWOS-themed standalone launcher with approved artwork, rounded cards, themed dropdowns and a large Play button.
- Automatically saves and restores all six options: display size, internal rendering, window mode, FXAA, controller routing and keyboard emulation.
- Uses the same settings parser and game-argument builder for standalone and RecompLauncher starts, with applied settings recorded in `logs/launcher.log`.
- Prepares game content in the background, keeps the window responsive, and returns to a ready state after the game closes.
- Documents the fix for manually configured RecompLauncher entries pointing to an older standalone executable: enable Easy Setup for the current portable installation.
- Retains the 720p/1440p/2160p presets, existing HD content, game/runtime and save formats. Separate installations do not automatically share saves.
- Complete ROM-free Windows x64 portable ZIP; bring your supported original World Xbox 360 LIVE package. Extract to a short writable path.
- Verified schema, all 18 setting choices, 18 display/render combinations, original import/rebuild recovery, 154 graphics checks at each rendering scale, controller routing and save persistence. Actual UI Play and settings restoration passed; a real RecompLauncher start applied selected 2160p and FXAA settings. No new complete-match or low-spec FPS benchmark is claimed.

See [setup](docs/RECOMPLAUNCHER.md) and [launcher validation](docs/LAUNCHER-VALIDATION.json).

# SWOS HD Edition 1.0.4 — Enhanced Graphics performance presets

- Separates internal rendering from display/window size in both launchers.
- Adds 720p Performance (new default), 1440p Quality and 2160p Ultra (previous quality).
- Adds a 1280 × 720 display preset while retaining larger and ultrawide output options.
- Keeps the existing HD assets, game/runtime, synchronous shader compilation and game rules.
- Verified all 18 display/render combinations and actual GPU scales 1×/2×/3×; 154 graphics checks at each scale, save persistence and controller routing passed. No weak-hardware FPS improvement has been measured.

See [performance settings](docs/PERFORMANCE.md). The published 1.0.3 launcher does not yet include these controls.

# SWOS HD Edition 1.0.3 — RecompLauncher and native achievements

- Adds ROM-free Windows x64 portable packaging, with `recomplauncher.json` included automatically at the archive root.
- Easy Setup verifies the original World Xbox 360 LIVE package and prepares HD content offline using the existing STFS importer and patches.
- The same launcher accepts windowless `--prepare` and direct `--play`, waits for the game to close, and exposes display/controller options through RecompLauncher.
- Under RecompLauncher, saves, settings, cache, logs and retained setup sources use its managed `recompdata` folder. Existing standalone installs retain their per-user location; no automatic save copying or format change occurs.
- Setup reuses current content, recovers from interrupted staging and can rebuild from retained local sources after updates without the original package. No self-update path is added.
- Adds the official Recomp Achievements SDK bridge for the twelve original Xbox 360 achievements / 200 original Gamerscore, read from the player's copy. Original Xbox Live-only requirements remain unavailable offline.
- Isolated tests cover the original catalog, earlier/new unlock callbacks, duplicate suppression, save-open filtering and outgoing SDK messages. Launcher quiet acknowledgement was not observed; live overlays, cloud awards and catalog approval remain unverified. See [achievement validation](docs/ACHIEVEMENTS-VALIDATION.json).
- Windows only. Native Linux/macOS, Proton/Steam Deck and a fresh physical multiplayer playthrough are not claimed.

See [RecompLauncher setup](docs/RECOMPLAUNCHER.md) and [integration verification](docs/RECOMPLAUNCHER-REPORT.md).

# SWOS HD Edition 1.0.2 — Original-style app icon

Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix

- Embeds the accepted original-style icon in the game executable, English launcher and both installer variants.
- Uses the same icon for application title bars and new desktop shortcuts.
- Includes PNG artwork and a Windows ICO with 16, 24, 32, 48, 64, 128 and 256 pixel images.
- Retains the confirmed 1.0.1 gamepad fix, including shared single-player input, separate local multiplayer slots and optional keyboard emulation (off by default).
- No changes to rosters, gameplay rules, graphics profiles or save paths.

## Installation
Only complete releases are published. Use a new or empty installation folder; existing saves remain in the shared user-data folder. Windows may temporarily cache an old desktop shortcut image; recreating the shortcut uses the embedded new icon.

For the historical v1.0.2 standalone installer only, use SWOS-HD-1.0.2-No-ROM-Setup.exe and supply the original supported Xbox 360 LIVE package when asked. The private With-ROM installer must remain off GitHub.

Validation: accepted ICO pixels verified in all four executable icon-resource sets; 464 installed-file hashes checked for each installer; 154 graphics/runtime checks; seven controller-routing checks per mode; save-backend write/read persistence; invalid-ROM rejection and overwrite protection passed. Gamepad control was confirmed by the user for the previous 1.0.1 fix; no new physical multiplayer test is claimed.
