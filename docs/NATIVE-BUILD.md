# Public native source build (Windows x64)

This repository now includes the project's host, graphics and build changes.
It does **not** contain the original game's guest implementation, generated guest
C++, audio, extracted game files, or a roster/logo database. Guest C++ is generated
locally from the player's supported original package and remains a private build
output. Never commit it, a prepared installation, or diagnostic memory captures.

The clean source-build package uses the original data from that local copy.
It deliberately does not reproduce the legacy 2026/27 HD asset/roster payload:
that payload has inputs whose redistribution/reconstruction provenance has not
been fully cleared. Legacy releases are historical artifacts, not evidence that
those data inputs are now reproducible from this source-only path.

## Pinned sources and delivered binaries

- ReXGlue SDK **v0.10.1**, commit `bd833a2ab69d305f99ddf57418fc38ffec8af93d`.
  Every direct submodule is pinned in `native/dependencies.lock.json`; nested
  submodules are checked out at the gitlinks recorded by their pinned parent.
- Official Recomp Achievements SDK commit
  `e4646fba61fe46442ccbc87c1690a74dd9b73de5`; its vendored sources are unchanged.
- `native/src/` contains the shipped host additions: application/path setup,
  shared-controller routing, menu/crest lifetime, player palettes, number and
  replay overlays, cup/career compatibility hooks, and isolated smoke checks.
- `native/swos_manifest.toml` identifies extra function roots, non-local-jump
  handling and hook locations for the supported World image. It contains no
  disassembled/generated guest function bodies.
- `native/patches/swos-gpu-0.10.1.patch` contains the released GPU changes against
  that exact SDK revision: dynamic vertex-buffer residency checks, renderer-scale
  logging, bounded fetch diagnostics and an optional texture-binding diagnostic.
  Later experimental world-aspect/constant-capture edits are excluded.
- The released `rexruntime.dll` is byte-identical to the official 0.10.1 SDK asset;
  no project-specific runtime source patch was applied. The source-build target
  compiles this unmodified runtime instead of copying the prebuilt DLL.

See [NATIVE-PROVENANCE.json](NATIVE-PROVENANCE.json) for delivered hashes, source
hashes, the historical GPU comparison and regenerated guest-code verification.
The historical GPU rebuild has an identical `.text` section and identical section
contents after normalizing Windows import hints. It is not a byte-identical PE:
43 import hints differ with the Windows import libraries. The import names match.
The full source build has different toolchain/link/layout fingerprints from the
historical release; binary hash equality is not claimed for it.

Two public-build diagnostics differ from the historical host snapshot: startup
options are logged before isolated tests exit, and the original-data graphics
self-test initializes its own memory pointer rather than depending on the HD
data-mod loader. The resource icon path is parameterized for out-of-tree builds.
Historical source hashes and these deltas are recorded explicitly.

## Build prerequisites

Use a short writable checkout/dependency/build path. Windows x64, CMake 3.25+,
Ninja, LLVM Clang 18+ (tested with 21.1.8), Python 3, Git, MSVC C++ headers/libraries
and a Windows SDK are required. Run in an x64 Visual Studio developer environment
with `clang`, `clang++`, `cmake`, `ninja`, `git` and `python` on PATH. The tested
MSVC toolset was 14.44.35207 and the Windows SDK was 10.0.26100.0.

No game data or keys are downloaded by any script below. Fetching dependencies
requires network access; extraction, generation, compilation and packaging work
offline after the sources are fetched.

```text
python scripts/fetch_native_deps.py --root C:/swos-deps
python scripts/prepare_original.py --game C:/my-copy/SWOS-LIVE --output C:/swos-original

cmake -S . -B C:/swos-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld -DSWOS_DEPS_ROOT=C:/swos-deps -DSWOS_BUILD_GUEST=OFF
cmake --build C:/swos-build --target rexglue rexruntime rexgpu-swos-hd --parallel 4

cmake -S . -B C:/swos-build -DSWOS_BUILD_GUEST=ON -DSWOS_GAME_ROOT=C:/swos-original -DSWOS_CODEGEN=C:/swos-build/tools/rexglue.exe
cmake --build C:/swos-build --target swos rexruntime rexgpu-swos-hd --parallel 4
```

`rexruntime` and upstream `rexgpu-xenos` are real SHARED-library targets.
`rexgpu-swos-hd` is the public convenience target depending on that real GPU
library, whose output name is set to `rexgpu-swos-hd.dll`. `swos` is a real
executable target linking the local guest object library, runtime and achievement
SDK. Outputs are under `C:/swos-build/bin-hd-menu/`. The `rexglue` target builds
the code-generation tool from source before it is used. No prebuilt SDK/runtime
or old `public-payload.zip` is required by this workflow.

The dependency fetcher selects the Windows-required submodules by default;
`--all-platforms` additionally fetches all other pinned platform dependencies.
Windows checkouts with symlinks disabled are supported: the CMake wrapper points
libmspack at the pinned real source/header directory without editing its contents.
The exact historical GPU patch is verified before every configure. Extra SDK
source modifications are refused.

## Build the clean ROM-free payload

```text
python scripts/build_source_payload.py --game C:/my-copy/SWOS-LIVE --native-bin C:/swos-build/bin-hd-menu --output C:/swos-package
```

This compiles the C# launcher from this repository and creates the complete
`C:/swos-package.zip` plus its SHA-256 sidecar. It takes only the new native build
outputs and the player's local original package, not the legacy private payload.
`content.zip` contains a JSON copy/hash manifest with 414 original-file records;
it contains **no original file bytes, audio, guest source or asset-patch literals**.
On first Play, the existing verified STFS importer reconstructs those files locally.
The native host builds necessarily include the locally compiled guest implementation;
keep that generated source private. This task publishes host/build sources and the
GPU patch, not a new game binary or reconstructed game data.

`source-profile.json` selects the clean original-data profile. Its launch arguments
use `--game_data_root` and omit the external HD-data profile, appearance tables,
crest atlas and roster patch. This preserves the six standard launcher controls.
For source-built original data, use the game's own graphics option to choose
Enhanced graphics. The custom GPU fix and scaling controls still apply.

## Six launcher settings to runtime

Both graphical Play and headless `--play --data=...` read `{data}/settings.json`.
`PortableContent.Settings` parses it; `Launcher.ConfiguredArguments` validates it;
`Launcher.LaunchArguments` builds the same native command line. The GUI saves all
six choices on change. RecompLauncher writes those keys using `recomplauncher.json`
and starts `SWOS HD Launcher.exe --play --data={data}` directly.

| JSON key | Native startup effect |
|---|---|
| `display` | `--window_width` and `--window_height`; independent of internal scale |
| `render` | 720p/1440p/2160p → 1/2/3 for **all three** `resolution_scale`, `draw_resolution_scale_x`, `draw_resolution_scale_y` flags |
| `window` | `--fullscreen`; `auto` selects fullscreen only for `RECOMPLAUNCHER_MODE=bigpicture` |
| `fxaa` | `--swap_post_effect=fxaa` or `none` |
| `shared_controller` | `--swos_shared_controller`; host chooses SharedAssignment or separate slots |
| `keyboard` | `--mnk_mode`; input backend remains XInput |

Base video mode remains 1280×720. The GPU actually allocates/draws at 1×/2×/3×,
and logs the effective scale. FXAA is a presentation post-effect. Neither setting
is merely a UI label. `--print-launch` prints the plan; `logs/launcher.log` records
the actual launch and `logs/swos.log` records effective native options.

## Acceptance smoke checks with your own copy

```text
python scripts/smoke_source_build.py --package C:/swos-package --game C:/my-copy/SWOS-LIVE --work C:/swos-smoke --report C:/swos-smoke-report.json
```

The script imports the player's copy locally, checks the real launcher plans and
starts the new native binaries for all three render scales with FXAA on/off. It
checks the effective GPU/post-effect logs, isolated controller-routing checks and
the original 12-achievement/200-Gamerscore catalog plus callback/deduplication smoke
test. The achievement profile is isolated; it does not fabricate awards in a
personal or real RecompLauncher account. It is not a cloud-award/toast integration
test, a complete-match playthrough, or a physical multiplayer controller test.
The clean original profile runs 26 applicable graphics checks per render/FXAA
combination. The legacy mod's additional 128 checks are not claimed here.

Respect upstream license notices in `native/REXGLUE-LICENSE` and the fetched
dependencies. Original game material and third-party dataset/logo permissions are
not granted by this source publication. No original/generated guest code or data
is added to Git by these build scripts.
