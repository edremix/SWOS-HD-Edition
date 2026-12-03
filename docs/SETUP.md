# Setup and play

Start **SWOS HD Launcher.exe** from the installed folder or its desktop shortcut. The launcher and documentation are in English.

Select a display preset: 1920 x 1080, 2560 x 1440, 3840 x 2160, 3440 x 1440 (21:9), or 5120 x 1440 (32:9). Windowed 1920 x 1080 is the safe default. Enable Fullscreen only with a resolution your monitor supports. FXAA is optional. The renderer uses the tested HD preset and synchronous shader compilation.

The default **Any connected gamepad — single player** mode routes all connected XInput pads to player one. This avoids an unused or virtual controller occupying the first slot. Choose **Separate gamepads — local multiplayer** when each controller should control a different player. Keyboard emulation is off by default; enable it only if required.

An Xbox-compatible XInput controller is recommended. Use the controller D-pad/stick to navigate and the on-screen A/B prompts to accept or go back. Choose Single Player, then Friendly or a competition. Choose Enhanced graphics in the game's graphics options for the improved presentation.

## Saves and settings
New release saves and cache are stored in `%LOCALAPPDATA%\SWOS HD Edition\UserData`. Use **Open save folder** in the launcher. No personal saves are shipped. This folder is separate from previous development versions.

To migrate a previous career, close the game and back up both save folders first. Copy the contents of the old `userdata/2026-27` folder into the new UserData folder, retaining the profile folder structure. Cache files are optional and need not be copied. Existing careers keep their old serialized squads; start a new career to use new data. Do not copy someone else's profile or overwrite your only save copy.

## Troubleshooting
- Missing game data or wrong ROM: rerun the ROM-free installer into a new folder and choose the exact original unmodified Xbox 360 LIVE package. A folder, ZIP archive, DOS/Amiga ROM, or extracted default.xex is not accepted.
- Blank or oversized window: restart with 1920 x 1080 windowed. Keep proportions enabled; side bars are expected.
- Slow rendering: use a lower display preset and turn FXAA off. A modern Windows x64 PC and a compatible graphics driver are required; minimum hardware has not been exhaustively benchmarked.
- No controller response: select Any connected gamepad — single player, leave keyboard emulation off, connect an XInput controller before launching, and focus the game window. The game has not been fully validated for keyboard-only navigation.
- Diagnostic log: `%LOCALAPPDATA%\SWOS HD Edition\UserData\swos.log`. Review it before sharing because it may contain local paths.
- Antivirus/SmartScreen: these privately built executables are unsigned. No certificate or publisher reputation is claimed.

## Removal
Close the game, back up your UserData folder, and remove the installation folder and its desktop shortcut. This is a self-contained per-user installation, with no administrator requirement and no registered Windows uninstaller. Saves are outside the installation folder and are not removed automatically.
