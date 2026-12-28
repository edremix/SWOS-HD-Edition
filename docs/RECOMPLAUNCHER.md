# RecompLauncher support (Windows x64)

Use the complete `SWOS-HD-1.0.6-Windows-x64.zip`, not a setup EXE or a partial update. Extract to a short writable path such as `C:\Games\SWOS-HD`; deeply nested paths can exceed the existing importer's Windows path-length limit. The archive has `recomplauncher.json` and `SWOS HD Launcher.exe` at its root. It contains runtime binaries, HD additions and reconstruction patches, **no original game package, extracted original assets, keys or personal saves**.

Add the portable folder through RecompLauncher's Developer tools → Add a build, or install the portable release when offered in its catalog. Easy Setup asks for the original unmodified **SWOS (World) Xbox 360 LIVE package**, title ID `58410869`, commonly an extensionless file inside `58410869/000D0000`. This is an XBLA download, not a disc game; an ISO, ZIP, DOS/Amiga copy or an extracted `default.xex` is not accepted. The package's documented SHA-256 is `51bf38f8fd0f2bcc9a048f7facf761ba91906beb97aefda55c26aed3c4e2887d`.

Setup verifies the package and its STFS blocks using the existing importer, applies the existing HD patches and verifies every reconstructed file. It runs offline and without windows or administrator access. The same shipped launcher handles `--prepare` and `--play`; Play bypasses its own settings window and waits until the game exits. Display size, window mode, FXAA, controller routing and optional keyboard emulation are available in RecompLauncher's settings.

Automatic window mode uses fullscreen in Big Picture and a window on the desktop. Input remains XInput, with Xbox prompts; PlayStation/Steam Deck/Proton support has not been tested or claimed. Ultrawide settings preserve the existing side bars and field of view.

## Data and updates

The 1.0.4 launcher separates **Internal rendering** from display size:
720p (recommended), 1440p and 2160p (previous quality). It also adds a 1280 × 720
display preset. Choose 720p internal rendering and FXAA off for lower GPU load;
HD assets remain enabled. See [performance settings](PERFORMANCE.md).

With RecompLauncher, `RECOMPLAUNCHER_DATA` (also accepted as `--data=<folder>`) is the single writable data root:

- `saves/`: the runtime's existing profile and save format, backed up by RecompLauncher.
- `settings.json`: the six launcher settings, also backed up.
- `cache/`: shader cache, excluded from save backups.
- `logs/`: runtime logs and relative diagnostic output (the game starts with the data folder as its working directory).
- `build/`: retained original source files, a preparation fingerprint and disposable staging. These game files stay local and are excluded from save backups.

Reconstructed game files go under `{install}/mods/2026-27-menu/game`; those reconstructed paths are not shipped in the portable archive. They are regenerated when patches change. The release's HD additions and programs stay under `{install}`. Preparation cleans its own leftover staging and uses an OS-released exclusive file handle, so cancellation does not leave a permanent lock. A completed current build prints `progress 1 Already built`. Future releases can rebuild from the retained local source without asking for the original package again; damaged retained data requires selecting the original copy again.

Existing **standalone installer** saves keep their usual location. RecompLauncher uses its managed data folder instead and does not silently copy another installation's saves. Use a backed-up save and the launcher's restore/import controls when moving between installations; the format is unchanged. No old location is listed in this manifest.

Outside RecompLauncher, the portable launcher uses `recompdata` beside itself. With no arguments it opens the familiar settings window and offers an original-package picker if needed. Existing installed editions without `content.zip` keep their normal per-user data location and manual launch behavior.

## Standalone launcher redesign (1.0.5)

The standalone launcher now has a dark SWOS-themed interface, the edition's approved artwork,
clear graphics and controller cards, and a large Play button. All six settings are restored
when it opens and saved automatically when changed. The standalone window and RecompLauncher
use the same settings parser and game-argument builder. Preparation runs in the background
so the window remains responsive. `logs/launcher.log` records the selected program, settings
file and applied game arguments for troubleshooting.

If RecompLauncher's settings appear to be ignored and an old standalone window opens instead,
check **Manage → Game launch → Easy Setup**. A manually selected executable from an older
installation starts that older launcher and bypasses the project's managed launch flow.
Enable Easy Setup for the complete portable installation, then prepare it with your supported
original package. Existing standalone saves are not automatically copied between installations.
Do not select an older executable as a workaround: start the installed portable release.

## Command line

```text
"SWOS HD Launcher.exe" --prepare --game="C:\My Games\SWOS LIVE package" --data="C:\My Library\SWOS\recompdata"
"SWOS HD Launcher.exe" --play --data="C:\My Library\SWOS\recompdata"
```

`--game=<path>` is one argument so RecompLauncher can omit it when rebuilding from retained sources. `--prepare` prints UTF-8 `progress` lines and `wrong-input game ...` for an invalid selected package; errors return 2. `--print-launch` prints the resolved executable, working directory and arguments without launching, for diagnostics. No self-update, repair download, telemetry, runtime SDK download or network access occurs in these paths.

## Packaging

For native Recomp Achievements support, see [ACHIEVEMENTS.md](ACHIEVEMENTS.md).
Its complete build replaces the native runtime and includes SDK license notices.
The original Xbox Live-only requirements remain unchanged. Launcher return-channel
toasts and account/cloud awards still need live validation.

Requires Windows, .NET Framework 4.8 and Python 3. Run:

```text
python scripts/package_portable.py --payload PATH/TO/public-payload.zip --version 1.0.6 --output dist
```

The ROM-free payload is produced by the existing private HD asset pipeline and is not committed here. This repository still does not contain the full rebuildable game recompile. The script reuses the known runtime from that payload, compiles the new launcher, includes the manifest automatically and emits one complete `Windows-x64.zip` plus its `.sha256` sidecar. Do not upload a prepared folder or its `recompdata`, or a private With-ROM package. Publish only the clean portable archive. Linux, macOS and Android native builds are not shipped; Proton/Steam Deck remain untested.

See [RecompLauncher's integration guide](https://github.com/elripalda/RecompLauncher/blob/main/docs/ADD-SUPPORT.md) and [developer standards](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md).
