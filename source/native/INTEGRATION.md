# Native achievement bridge integration (ReXGlue 0.10.1)

This folder retains the earlier standalone bridge integration reference. The
complete public host and graphics build is now in the root CMake project and
`native/`. Follow [NATIVE-BUILD.md](../../docs/NATIVE-BUILD.md), the exact
[dependency lock](../../native/dependencies.lock.json), and
[provenance report](../../docs/NATIVE-PROVENANCE.json). The private native
development tree is no longer required for the clean original-data source build.
The legacy HD data/roster payload is a separate, not fully cleared input and is
not reproduced or published by the new source-only workflow.

1. Copy `swos_achievements.cpp/.h` into the native project's `src` directory.
   Enable C as well as CXX in `project()`, add the `.cpp` to the executable sources,
   and include the CMake fragment below after creating the executable target.
2. Obtain the official SDK at revision
   `e4646fba61fe46442ccbc87c1690a74dd9b73de5` from
   https://github.com/elripalda/RecompAchievements. Set `SWOS_ACHIEVEMENTS_SDK`
   to its root. Keep its source unchanged and retain license notices.
3. Include `swos_achievements.h` in `swos_app.h`. Add a private
   `std::unique_ptr<rex::ui::ImGuiDialog> achievement_pump_;` member.
   In `OnCreateDialogs(drawer)`, assign
   `achievement_pump_=SwosCreateAchievementPump(drawer);`.
4. In `OnPostSetup()`, after native achievement metadata is loaded and after
   early-exit diagnostics, call `SwosInitializeAchievements(runtime(), developer)`.
   The production build marks player/number/projection probes as developer sessions.
   It does not initialize the SDK for unrelated isolated graphics/save/input tests.
5. Override `CreateAchievementNotificationDialog()` to return
   `SwosWrapAchievementNotification(imgui_drawer(),
   rex::ReXApp::CreateAchievementNotificationDialog())`. This retains the existing
   native toast implementation unless the SDK requests quiet notifications.
6. In `OnShutdown()`, reset `achievement_pump_` and call
   `SwosShutdownAchievements()` before destroying runtime state.
7. Append the manifest hook below and regenerate the guest code. In the supported
   World build it inserts `SwosAchievementContentOpen(ctx.r5,ctx.r6)` immediately
   before `__imp__XamContentCreateEx` at guest instruction `0x822147E4`.
   Make its declaration visible to the generated translation unit. Do not copy
   these addresses to another game revision without verifying the instruction.

```cmake
set(SWOS_ACHIEVEMENTS_SDK "" CACHE PATH "Official RecompAchievements source root")
set(RL_ACH_RETROACHIEVEMENTS OFF CACHE BOOL "Native Xbox achievements only" FORCE)
add_subdirectory("${SWOS_ACHIEVEMENTS_SDK}/sdk" "${CMAKE_CURRENT_BINARY_DIR}/recomp-achievements")
target_link_libraries(swos PRIVATE rl_achievements)
```

```toml
[[entrypoint.midasm_hook]]
address = 0x822147E4
name = "SwosAchievementContentOpen"
registers = ["r5", "r6"]
after_instruction = false
```

The saved-content hook checks big-endian `XCONTENT_DATA.content_type` at offset
4 and the low four disposition bits. Only SAVEDGAME + OPEN_EXISTING signals a
load. It runs before the asynchronous open/read, so a failed existing-save open
conservatively signals a load as well. Save serialization is unchanged.

For isolated diagnostics only, expose `swos_achievement_test` as a boolean CVar
and call `SwosTestAchievements(*runtime())` before normal bridge initialization.
The test refuses personal data roots and real launcher sessions. Use a fresh
`achievement-engine-test` profile and `RL_ACH_TEST=1`. The public
`scripts/smoke_source_build.py` creates the isolated profile. Never distribute
its profiles, reconstructed data or metadata logs. Cloud awards are not tested.
