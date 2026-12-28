# Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix

<img src="assets/icons/swos-original-style-v2.png" width="180" alt="SWOS original-style app icon">

<a href="https://recomplauncher.com/game/swos-hd-edition"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

RecompLauncher integration: the complete **Windows x64 portable ZIP** uses Easy Setup with your original World Xbox 360 LIVE package, direct Play, display/controller settings and managed saves. See [RecompLauncher setup and packaging](docs/RECOMPLAUNCHER.md). Use the current complete portable release; the earlier v1.0.2 installer does not contain this integration.

Unofficial Windows HD edition of the Xbox 360 game, with improved presentation and practical 2026/27-themed team data.

The current portable build also includes a native **Recomp Achievements bridge** for
the twelve original Xbox 360 achievements (200 original Gamerscore), using metadata
from your own game. Original Xbox Live-only conditions remain unavailable offline.
See [achievement support, verification and remaining service checks](docs/ACHIEVEMENTS.md).
The published v1.0.2 installer does not include this bridge.

<a href="https://www.buymeacoffee.com/edremix" target="_blank"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" style="height: 60px !important;width: 217px !important;" ></a>

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/J3J51IXR7B)

Internal rendering is now selectable: **720p Performance (default)**, **1440p Quality** and **2160p Ultra (previous quality)**. Display size is independent; HD assets remain available in every mode. See [performance settings](docs/PERFORMANCE.md).

## Download and install

**[Download the complete ROM-free portable ZIP — v1.0.6](https://github.com/edremix/SWOS-HD-Edition/releases/download/v1.0.6/SWOS-HD-1.0.6-Windows-x64.zip)**

Version 1.0.6 fixes the Recomp Achievements game identity reported by the native
bridge. Version 1.0.5 added a redesigned dark SWOS launcher with the edition's artwork,
rounded cards and buttons, clear graphics/controller settings and a large Play button.
All six options are saved automatically and restored on reopening. Both launch paths
use the same settings parser. If RecompLauncher opens an old standalone launcher
instead of applying its settings, enable **Manage → Game launch → Easy Setup**
for the installed portable build. See [launcher validation](docs/LAUNCHER-VALIDATION.json).

Extract into a new writable folder and run **SWOS HD Launcher.exe**, or add the
folder through RecompLauncher's Developer tools. Supply your supported original
World Xbox 360 LIVE package when asked. No setup EXE or administrator access is
needed. See [portable installation and settings](docs/RECOMPLAUNCHER.md).
Achievement cloud awards and launcher toast suppression remain unverified;
the release includes the bridge with those limitations documented.

The earlier installer remains available below and does not include RecompLauncher
or the new native achievement bridge:

**[Download the ROM-free installer — v1.0.2](https://github.com/edremix/SWOS-HD-Edition/releases/download/v1.0.2/SWOS-HD-1.0.2-No-ROM-Setup.exe)**

You must supply the supported original, unmodified **Sensible World of Soccer (World) Xbox 360 LIVE package**, title ID **58410869**. The installer asks for that file, checks its SHA-256 and STFS blocks, then integrates the game data locally. It never modifies or uploads your source ROM. A ZIP archive, extracted default.xex, DOS copy or Amiga disk image is not accepted. The exact supported hash is in the installation guide.

For the historical v1.0.2 standalone installer only:

1. Run the installer and select your original Xbox 360 package.
2. Choose a new or empty installation folder.
3. Start **SWOS HD Launcher.exe** and select a display preset.
4. For solo play keep **Any connected gamepad — single player** selected, with keyboard emulation off. For local multiplayer select **Separate gamepads — local multiplayer**.

The current v1.0.6 release is a complete portable ZIP, not an installer. Use a fresh writable folder and select your original game when prompted. The older installer retains saves under `%LOCALAPPDATA%\\SWOS HD Edition\\UserData`; standalone portable and RecompLauncher data paths are separate. See the [portable guide](docs/RECOMPLAUNCHER.md).

**[Installation guide: current portable and legacy installer](docs/INSTALLATION.md) · [Setup and troubleshooting](docs/SETUP.md) · [Full improvements](docs/IMPROVEMENTS.md) · [Release notes](RELEASE-NOTES.md)**

## Version 1.0.2 icon update

The accepted original-style icon is embedded in the game, launcher and installers, and used by new desktop shortcuts. [Windows ICO](assets/icons/swos-original-style-v2.ico) · [PNG artwork](assets/icons/swos-original-style-v2.png). The controller fix from v1.0.1 is retained.

## HD Edition highlights

- Higher-resolution rendering, improved pitch textures, anisotropic filtering and optional FXAA.
- Sharper unified menus and lettering, refined colours, fitted sponsor boards, club crests and competition/league logos.
- Improved player skin/hair palettes and reviewed individual colour assignments; corrected extended shirt numbers and replay indicator placement.
- Practical data checks across **1,342 club teams**, **143 national teams**, and **8,562 club-player slots** with approximated pinned FC27 values.
- Five custom competitions: 32-team FIFA World Cup 2026, 24-team UEFA EURO 2028, and three 36-team UEFA club cups using groups followed by knockout rounds.
- Career start-season display 2026/27, team-selection crash fixes, career initialization fixes, and save/load persistence fixes.
- 16:9, 21:9 and 32:9 output presets, including 5120 x 1440. Black bars and legacy menu scaling remain; the pitch camera is **not expanded**.

## Screenshots

![SWOS HD 1.0.5 launcher with saved graphics and controller settings](https://github.com/edremix/SWOS-HD-Edition/releases/download/v1.0.5/SWOS-HD-1.0.5-Launcher.png)

![HD single-player menu at 5120 x 1440 output](screenshots/05-single-player-32x9.jpg)

[All screenshots and capture notes](SCREENSHOTS.md). These are actual captures; the ultrawide images show the output and its side bars, not a wider field of view. Current on-pitch captures are not included.

## Requirements and saves

Windows 10/11 x64, .NET Framework 4.8, a compatible graphics driver, and an Xbox-compatible XInput controller are recommended. Minimum hardware has not been exhaustively benchmarked. Installation works offline, requires your original game package, and needs at least 1 GB of free space for working files.

Saves and cache are stored under `%LOCALAPPDATA%\SWOS HD Edition\UserData`. No personal saves are distributed. Existing careers retain their serialized squad data; start a new career to use new squads.

## Version 1.0.1 controller fix

All connected gamepads can feed player one in the default solo mode, preventing unused or virtual controllers in earlier Windows slots from blocking your pad. Separate-player controller slots remain available for local multiplayer. The user confirmed working gamepad control after this fix.

Validation: **154 graphics/runtime checks**, **seven controller-routing checks** per tested mode, save-backend write/read persistence, installer file hashes, invalid-ROM rejection and overwrite protection. See [VALIDATION.json](VALIDATION.json). A new physical multiplayer test is not claimed.

## Limitations and credits

Rosters, values and appearances are practical approximations. Some national squads use older official tournament lists or secondary public snapshots. There are 16 active player slots per team, simplified fine kit details, and no new FUTWIZ import. The custom UEFA formats are not the official league-phase format. Xbox Live online services are not provided.

The public host/graphics build is now available: [native build instructions](docs/NATIVE-BUILD.md), [exact provenance](docs/NATIVE-PROVENANCE.json), [dependency lock](native/dependencies.lock.json), and [source-build smoke results](docs/NATIVE-VALIDATION.json). The root CMake project builds `swos`, `rexruntime` and `rexgpu-swos-hd` from pinned sources with guest code generated locally from your copy. Generated guest code and game assets are not published. The clean source-package script needs no prebuilt private HD payload and excludes the legacy roster/logo data. The legacy 2026/27 HD payload is **not** claimed to be fully reproducible from cleared public data inputs; see the native-build document for that distinction.

Original game assets, club/sponsor marks and third-party components remain the property of their respective rights holders. This is an unofficial fan project. No blanket redistribution license is inferred from the ROM-free packaging. Read [Credits and distribution notes](docs/CREDITS.md). ReXGlue runtime license text is retained under [licenses](licenses).
