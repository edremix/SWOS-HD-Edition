# RecompLauncher integration report

## What I added

`recomplauncher.json` declares the project's repository, its supported original LIVE package, one stable entry point for preparation and Play, five settings (14 choices), save backup paths, build/log/cache/mods folders and useful actions. There was no prior manifest in the repository or v1.0.2 installer payload.

The opt-in launcher paths reuse the existing SHA-256/STFS checks and SHD1 patch decoder. Preparation is windowless, reports UTF-8 progress and invalid-input errors, verifies all outputs and writes its completion fingerprint last. Retained sources permit rebuilds without the selected package; stale staging and abandoned lock files do not prevent another run. Direct launch reads the managed settings, uses Big Picture's fullscreen default and keeps the parent process alive until the game exits. No-argument standalone launch retains its normal window and choices.

Portable packaging creates one complete `Windows-x64.zip`, automatically placing the manifest at its root. It ships no setup installer, original package, original extracted game files, prepared build, saves or keys. The theme-aware README badge links to recomplauncher.com: matching `edremix/SWOS-HD-Edition` against the current catalog returned no listing on 11 December 2026.

## What I checked, and how

- Validated against the complete current upstream JSON Schema using Python jsonschema 4.26.0.
- Built the x64 .NET Framework launcher and complete portable ZIP using the existing verified runtime. The native game binary was not rebuilt or changed.
- Verified all 414 reconstructed file hashes using the supported original package; tested wrong-copy rejection, Already built, missing-output/stale-stage recovery and regeneration from retained sources with no original input. The package SHA-256 comes from the project's previously documented installation guide and payload. No CRC32/size dump values were invented or added.
- Resolved and checked all 14 settings choices, data/cache/save/log paths and desktop/Big Picture defaults. Started the no-argument normal launcher and direct Play; observed the expected Windows game window and closed the test. A new complete match is not claimed.
- Ran the shipped runtime with the integration's resolved paths: 154 graphics checks, save-backend write/read persistence and seven controller-routing checks in each shared/separate mode passed. Tests used dedicated disposable data, never personal saves.
- Searched launcher/installer sources and available native game sources for update checks, repair/download paths and network clients. None exist; no self-update can run under `RECOMPLAUNCHER=1`. The executable remains in its installed location and no program is copied into the generated build.
- Traced writes: runtime user data is `{data}/saves`, shader cache is `{data}/cache`, explicit logs are `{data}/logs/swos.log`; relative crash/draw diagnostics use `{data}/logs` because the working directory is `{data}`. Only reconstructed content goes into unshipped paths beneath `{install}/mods/2026-27-menu/game`; local retained sources/staging/marker stay in `{data}/build`. No old data path is listed in the manifest and no save migration code was added.
- RecompLauncher's installed Developer screen was inspected, but its native folder picker could not be completed reliably through automation. In-app Developer validation and a full Easy Setup UI playthrough remain unverified. Linux/macOS/Proton/Steam Deck/Android were not built or tested; only a Windows program is shipped.

## Things that would make the recomp better

- Native Linux/macOS builds (large): portable native builds would avoid relying on an untested Windows compatibility layer for Steam Deck and Mac players.
- Broader controller support and remapping (medium): the runtime uses SDL3, but this tested release selects XInput and Xbox prompts; PlayStation glyphs and other controller families are not integrated here.
- Recomp Achievements: the follow-up native bridge now forwards the original catalog and runtime unlocks through the official SDK. See [the implementation, evidence and remaining live checks](ACHIEVEMENTS.md). Launcher quiet acknowledgement, cloud awards and catalog approval remain unverified; RetroAchievements and custom leaderboards were not added.
- Complete public reproducible build pipeline (large): this public repository still lacks the full game recompile sources and the generated ROM-free HD patch payload. The portable script can reproduce the new wrapper/package from the existing payload, but cannot create that payload from a clean checkout.
- Full controller-only quit/setup and physical multiplayer regression (medium): the runtime and default gamepad route are tested; a complete couch-mode playthrough and physical multi-pad match remain to be checked.

## Anything I wasn't sure about

The game is an XBLA download, so the accepted original format remains its verified STFS LIVE package, not the guide's disc-game ISO example. No alternate original formats are advertised. There is no native Linux release whose paths could be traced; on an untested Proton run, the same Windows wrapper should receive Windows-form data paths, but that is not claimed as tested support.

## Make it yours on RecompLauncher

A free [developer account](https://recomplauncher.com/dev), signed in with GitHub, lets the owner claim this recomp after listing. Once approved, it can show the Verified developer badge, expose page/art editing and player reports, and make new releases reach players faster. No account or listing was submitted by this change.
