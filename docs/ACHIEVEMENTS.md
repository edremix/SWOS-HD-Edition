# Recomp Achievements

Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix

The native bridge forwards the original Xbox 360 achievement events to the
[official Recomp Achievements SDK](https://github.com/elripalda/RecompAchievements).
It reads the twelve original achievements (200 original Gamerscore) from your own
supported game copy. IDs, names, descriptions, scores and game conditions are
preserved. Recomp points are assigned by the service; 200 Gamerscore does not mean
200 Recomp points. No original achievement database or game files are bundled.

## Playing

Use the complete portable build with RecompLauncher. The launcher supplies
`RL_SESSION`; the game publishes its native catalog and forwards new unlocks.
Already unlocked achievements are reported through the SDK's earlier/Casual path.
Existing-save open requests notify the SDK before asynchronous reads can import
progress. A failed existing-save open conservatively signals a load too. Creating
or overwriting a save does not signal a load. The save format is unchanged.
Developer diagnostics mark their session Casual. The SDK controls the launcher
connection and reconnect queue. When it requests quiet toasts, the bridge suppresses
the corresponding native notification. Standalone play retains native achievements;
this integration does not sign in to Xbox Live or synchronize an Xbox profile.

Two original achievements require Xbox Live and remain unavailable without that
service: **World Of Friends** and **Goalscoring Superstar Hero**. Their conditions
have not been replaced by local match conditions. The public RecompLauncher catalog
now lists the original 12 achievements for 200 Gamerscore. The public RecompLauncher
game key is `swos-hd-edition`. Account-level awards and full gameplay unlock coverage
remain separate from the catalog listing.
The public CMake bridge at `native/src/swos_achievements.cpp` is mirrored by the
same implementation under `source/native/swos_achievements.cpp`.

## Verification and limits

The isolated runtime test checks the original 12-entry/200-Gamerscore catalog,
unique IDs, earlier unlocks, a new runtime unlock callback, duplicate suppression
and save-open filtering. Test unlocks are restricted to a fresh
`achievement-engine-test` profile and `RL_ACH_TEST=1`; a real launcher session is
refused. These simulated profiles are excluded from release archives.

`scripts/check_achievement_channel.py` tests a private Windows named pipe. It
requires the launcher quiet acknowledgement by default; `--outbound-only` explicitly
limits verification to outgoing catalog, Casual, earlier/new unlock and save-load
messages. The development host received these outgoing messages, but the SDK did
not observe the return-channel quiet acknowledgement. Full launcher overlay and
account/cloud awards therefore remain unverified. A complete gameplay-earned
12-achievement run is also not claimed.

## Bridge identity and live catalog

The installed 1.0.5 executable reported an empty game key and version `1.0.3`.
The 1.0.6 native source and rebuilt executable report `swos-hd-edition` and
`1.0.6`. Release 1.0.7 changes RecompLauncher launch metadata only, so it retains
that same achievement bridge and service version. The live catalog now shows the
original 12 achievements / 200 Gamerscore. Two Xbox Live-only conditions remain
unavailable offline; the bridge does not replace them with local conditions.

## Building the native bridge

The public repository includes the new bridge under `source/native`, not the
private generated game code or complete HD asset pipeline. Follow
`source/native/INTEGRATION.md` when integrating into the native ReXGlue project.
Use official SDK revision `e4646fba61fe46442ccbc87c1690a74dd9b73de5` with
RetroAchievements disabled. The SDK and its bundled dependencies retain their
licenses; complete achievement-enabled portable packages include the notices in
`docs/licenses/recomp-achievements`.

```text
python scripts/package_portable.py --payload PATH/public-payload.zip --version 1.0.6 --output PATH/fresh-output --runtime PATH/bin-achievements-release --achievement-sdk PATH/RecompAchievements
```

Only complete ROM-free archives are intended for public distribution. Never
upload prepared content, original game packages, imported metadata test logs,
personal saves or test unlock profiles.
