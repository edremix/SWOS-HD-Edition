# HD Edition improvements

## Presentation and graphics
- Native Windows PC recompile based on ReXGlue, with a custom HD rendering plugin.
- Higher-resolution rendering, improved pitch textures and surface detail, anisotropic filtering and optional FXAA.
- Unified sharper menu lettering, adjusted letter spacing (including the letter I), stronger blue backgrounds and refined button graphics.
- More natural enhanced-mode skin palettes, blonde/brown/auburn hair support and individual reviewed colour rules. Dark hair is preserved where assigned.
- Improved club crests, league and competition logos in supported menus and match screens; corrected crest selection and visibility lifetime.
- Sponsor boards redesigned and fitted proportionally, including Heineken, PlayStation, Lay's, FedEx, Mastercard, crypto.com, bet365, Hyundai and Qatar Airways.
- Corrected extended shirt numbers, white number rendering, removal of stray replay-R sprite artifacts, and replay indicator positioning inside the visible game image.
- 16:9, 21:9 and 32:9 display presets, including 5120 x 1440. Proportions are preserved; black bars remain where appropriate. This release does not provide an expanded ultrawide pitch camera.

## Teams, players and competitions
- Practical 2026/27-themed data pass across 1,342 club teams in 65 country datasets and 143 national teams.
- Improved club/league names, kits and supported formations. 272 previously default club formations received approximate supported replacements.
- 8,562 club-player slots received approximate values from the pinned FC27 database; 135 additional national/cup slots were aligned with their club versions in the last pass.
- 82 non-European national squads replaced with real named players. Sources include existing FIFA/FC data, native club squads, dated official tournament lists and public squad snapshots.
- Additional reviewed player colour reuse, including 409 scoped assignments in the worldwide pass; five remaining club reserve placeholders replaced with real same-club source players.
- FIFA World Cup 2026: custom 32-team format, eight groups of four, then round of 16.
- UEFA EURO 2028: provisional national teams, 24 teams, six groups of four, then round of 16.
- UEFA Champions League, UEFA Europa League and UEFA Conference League: custom 36-team formats with six groups of six, then round of 16. These are not the official UEFA league-phase formats.
- Career start-season display corrected to 2026/27. Existing saved careers retain their serialized team data.

## Stability and persistence
- Fixes for missing player/ball/goal rendering, incomplete team lists, team-selection crashes, career initialization and save/load persistence.
- User-confirmed progression through the five updated competitions, including finals and presentation screens, plus career save/load checks during development.
- 154 automated graphics/runtime checks and isolated save-backend write/read checks passed on the packaged development build. These checks do not replace testing every club and career season.

## Known limits
- A practical approximation, not a fully certified current-season roster database. Some smaller national squads use historical official lists or secondary public snapshots.
- Sixteen active player slots per team. Extra real-world squad members cannot all be active simultaneously.
- Unsupported fine kit patterns, sponsors, exact appearances and unknown ratings remain simplified or unchanged. No new FUTWIZ import was performed.
- Online Xbox Live functionality is not provided. Local gameplay is the intended use.
- Ultrawide output does not expand the field of view. There is no claim of native 32:9 gameplay content.
