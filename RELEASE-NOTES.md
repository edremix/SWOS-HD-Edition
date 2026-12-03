# SWOS HD Edition 1.0.1 — Controller hotfix

Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix

- Default single-player mode now routes all connected gamepads to player one. Unused or virtual pads in earlier Windows slots no longer prevent a later pad from controlling player one.
- Separate gamepad slots remain selectable for local multiplayer.
- Keyboard emulation is optional and disabled by default.
- No changes to saves, rosters, graphics or competition data.

Seven controller-routing checks passed for merged input, separate input and disconnect/reconnect behavior. The live test detected the host's three controllers separately in multiplayer mode and one connected guest player in shared single-player mode. The user confirmed working gamepad control after this fix on 3 December 2026. Separate-controller multiplayer remains covered by automated routing checks; a new physical multiplayer test is not claimed.

Both installers were verified using 462 installed-file hashes, invalid-ROM rejection and overwrite protection. All 154 graphics/runtime checks and save-backend write/read checks passed.

## Update an existing 1.0.0 installation
Close the game and launcher. Extract SWOS-HD-1.0.1-Controller-Hotfix.zip into the existing game installation folder and replace SWOS HD Launcher.exe and bin-hd-menu/swos.exe. No ROM import or save migration is needed. Launch again and keep Any connected gamepad — single player selected, with keyboard emulation unchecked.

For a fresh installation use the 1.0.1 installer. The ROM-free installer requires the original supported Xbox 360 LIVE package. Keep the With-ROM variant private and off GitHub.
