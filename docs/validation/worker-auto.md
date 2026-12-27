# Empires 1.7.0 validation

December 26, 2026. Local Windows x64 build with MSVC C++17. Tests used isolated data. The player's campaign and archive were left alone.

## Victory race

The rules suite checked all 72 combinations of four nations, three sizes and six victory paths via a real campaign order. Additional cases cover original seats changing hands, a remaining enemy city after losing its capital, paired control, damaged Banks and a treasury one credit short. Progress is a measure of requirements met, never a probability of winning.

The campaign suite ran 144 games per map size with three climates, three difficulties, four starting lineups and four seeds per combination. Every seat used the computer player, including diplomacy. The main sample used seeds beginning at 11377. The second sample began at 103913 and varied the starting seat. Reproduce with `empires\build.cmd test` and then `build\empires\rivals.exe --alternate`.

| Wins by path | Classic | Large | Vast | Total | Share |
|---|---:|---:|---:|---:|---:|
| Dominion | 70 | 36 | 16 | 122 | 14.1% |
| Prosperity | 57 | 43 | 42 | 142 | 16.4% |
| Discovery | 46 | 44 | 44 | 134 | 15.5% |
| Influence | 37 | 56 | 64 | 157 | 18.2% |
| Concord | 42 | 46 | 49 | 137 | 15.9% |
| Starfarer | 36 | 63 | 73 | 172 | 19.9% |

| Sample | Dominion | Prosperity | Discovery | Influence | Concord | Starfarer |
|---|---:|---:|---:|---:|---:|---:|
| Main | 68 | 75 | 69 | 72 | 66 | 82 |
| Alternate | 54 | 67 | 65 | 85 | 71 | 90 |

All six paths won on all three sizes in both samples. None reached the legacy tiebreaker. Dominion was strongest on Classic and remained the hardest route on Vast. The longer distances make it harder to occupy every original capital. Starfarer won most often on Large and Vast. Patrol boats appeared in 315 campaigns and aircraft in 781. These observations count games with assets deployed, not attacks.

The two samples do not predict human play. Each result counts one ending, including paired victories. Nation bonuses affect production, food, money or science. The founding district and those bonuses weight the AI's opening choice. Every opening retains a chance and the win checks never inspect that preference. Trade can mark a capital, but a current sighting is still required to attack. Expeditionary armies pay normal survey and movement costs.

## Simulation and native controls

The rules suite passed 720 generated worlds. Cases cover land and coastal worker jobs, holds, construction assistance, multi-turn journeys, district disasters, all 30 building tiers, local graduate bonuses, formations, recovery, ranged combat, interception, patrolling and version 8 storage. Imported isolated archives from versions 1.0 through 1.6. New campaigns write version 8 slots. Imports use current victory requirements.

The full campaign and Theater build passed. The scripted campaign exercised clickable control targets, keyboard shortcuts and linked battles. New scenarios include sending a worker to a water hex, paying eight credits for a fishery, launching and moving a ship, finding ready aircraft during turn review, bombing adjacent hostile groups and firing at three and four hexes without advancing. Checked the rendered victory, research standings, city works, production, operations and targeting screens. Different DPI settings and prolonged human play were not tested.

## Local package


Verified the 1.7.0 Windows x64 ZIP and compared all three extracted files with the local build. All 148 native checks passed from a fresh extraction. The separate Theater trials passed six terrain cases, extreme odds, withdrawal and invalid orders. The original Abner 3.7.0 package passed its side-by-side check. The Empires 1.6.0 archive hash was unchanged. Verified both the new launcher and the previous shortcut's destination.

`Abner-Empires-v1.7.0-Windows-x64.zip` SHA-256

`bd784c201149b92d934419721a1d2f660b0e4799cded23ccb000d0dd2d82c758`
