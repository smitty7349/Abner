# Empires 1.12.0 validation

26 December 2026. Local Windows x64 candidate for [T-051](../tasks/T-051-empires-armed-forces.md). The [player guide](../../empires/PLAY.txt) describes every campaign unit. All tests ran against isolated maps, fixtures or extracted copies.

## Rules and saved games

- `empires\build.cmd rules` passed the 720-world suite and production, requirements and version 9 reloads for all 20 land, 12 naval and eight air types. The suite includes all 72 combinations of four nations, three sizes and six objective victories.
- Cases include spent movement after a landing, embarking actual soldiers, mine clearing, sonar and hidden submarines, air defense, carrier flights, prepared counters, siege escorts, rocket cooldowns, disrupted roads and malformed manifests.
- Workers on bare dunes earned zero credits. A mine and a road cost 16 credits together and raised income by two ore and two credits per turn after the worker left. The rule test exercised both build orders.
- `build\empires\check.exe --roster-saves` with the paths of the archived and automatic 1.7 QA saves passed 476 write and reload cycles across the fixtures and nine simulated campaigns. New slots use version 9. Older slots stay intact.

## Computer campaigns

Run `empires\build.cmd test`, then `build\empires\rivals.exe --alternate`. Each sample covers three sizes, three climates, three difficulty settings and four lineups. The alternate sample changes seeds and rotates the first player. All 864 campaigns ended with a winner. Each column covers 288 matches.

| Victory | Classic | Large | Vast | Total |
| --- | ---: | ---: | ---: | ---: |
| Dominion | 65 | 39 | 14 | 118 |
| Prosperity | 61 | 53 | 44 | 158 |
| Discovery | 47 | 36 | 40 | 123 |
| Influence | 37 | 50 | 70 | 157 |
| Concord | 46 | 49 | 45 | 140 |
| Starfarer | 32 | 61 | 75 | 168 |
| Legacy tiebreak | 0 | 0 | 0 | 0 |

All 40 types appeared in the logs. A ground count means a city's active project trained that type at an observation point. A ship or aircraft count requires a live vessel or aircraft at a city. Each type counts once per match. The tests do not measure battle participation or human preferences.

Fleets appeared in 768 matches, troop transports in 182 and submarines in 214. Fleet carriers appeared in 10, electronic warfare planes in 19 and anti-tank guns entered production in 21. Dominion won 14 Vast games. Watch late unlocks and long-distance invasions in human games before adjusting costs or victory requirements.

## Windows package

Ran `empires\build.cmd` and `empires\package.ps1`, then extracted the zip to a new directory. The extracted `Empires.exe --verify` passed 161 checks including training pages, mixed formations, loading passengers, deck launches, worker automation and the linked 3D battle. Visually checked the local works, advanced training and fleet panels. The extracted Theater passed `empires\battle\verify.ps1` across six maps, extreme odds, withdrawal and invalid orders. Theater receives campaign strength and uses its own tactical units.

`empires\package.ps1 -Check` verified version metadata, the two executables, PLAY.txt and the archive checksum. SHA-256 for `Abner-Empires-v1.12.0-Windows-x64.zip` is `903bfe32d33a09dd54e9bc764e4139d402a6587051cc21f48c35304a87561a6d`.
