# Empires 1.4.0 local verification

December 26, 2026. Windows x64, MSVC, generated worlds and isolated campaign saves.

## Rules and compatibility

- `empires\build.cmd test` passed 720 generated worlds and campaign regression scenarios. The suite exercised movement at zero civic orders, mixed formations, defensive orders, city recruitment, field reinforcement, new terrain effects, veteran modifiers, combat forecasts and turn economy.
- Checked solo scouts, a mixed group, civilian exclusions, manual takeover, stopping at enemy contact, blocked and fully explored routes, no double moves, fog limits and saves with invalid orders. The exploration tests include long routes with static opponents.
- Loaded 1.0, 1.1, 1.2 and 1.3 fixtures through the campaign checker. Old campaigns start with exploration off. Version 5 save slots retain exploration orders and each nation's chart of previously observed obstacles.

## Simulation

A separate scouting test ran 216 expeditions across 72 seeds with scouts, infantry and mixed groups. It advanced just the party, keeping other armies still, for up to 110 follow-up moves each. Initially 23 routes revisited the same location without discovering more territory. With remembered border reports the rerun had 12,324 follow-up moves, no such loops, no blocked departures and no war or annexation. The test does not guarantee complete coverage of islands or territory behind enemy lines.

All 432 AI campaigns finished. The 144 Classic runs took 33–77 rounds, Large 34–78 and Vast 39–76. Dominion won 29, 18 and 3 respectively. Opponents were spotted in 431 campaigns. Each map size saw every training type, though artillery appeared in the queues of only 18 Vast campaigns. These runs exercise the rules through victory. Balance still needs human playtesting.

## Windows build and package

- `empires\build.cmd` built Empires and Theater. `Empires.exe --verify` passed 108 checks in the build folder and again in a fresh ZIP extraction. Coverage includes sending only scouts from the capital after selecting twice, restoring the expedition, switching to fortification, field reinforcement, highland sight and defense, stopping militia outside cities and completing a campaign.
- Inspected campaign renders including the terrain guide, scout selection, highland sentry and battle council. Display scaling beyond the test configuration still needs hands-on playtesting.
- `empires\package.ps1 -Check` verified both executables, PLAY.txt, the folder, archive and checksum. Extracted files matched the three staged payloads. `empires\battle\verify.ps1` passed the extracted Theater on six maps, extreme odds, withdrawal and invalid orders.
- Checked the 1.4 launcher, target version and working directory. Archived the 1.3 shortcut and verified the [prior ZIP hash](unit-turns.md). `python tools/package.py --side-by-side --check` verified original Abner 3.7.0. This is a local candidate.

`Abner-Empires-v1.4.0-Windows-x64.zip` SHA-256

`6aac677ac1c9e7471c17ce9edd4aebc36e77f504b33d3807e39da742ca0fec33`
