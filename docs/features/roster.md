# Roster audit

Run `build.cmd roster` from the project root for a reproducible, headless usage report. It plays 15 full battles with local AI and disposable in-memory commanders. The command checks for completed matches lasting at least ten minutes and deployment of every trainable unit across the suite. No player profile is loaded or saved.

Each leader plays three times in seat zero, starting at rank one with their own specialty and no second branch. The fixtures use Riven Sound Blitz on Medium against Vale, Copper Wells Hill on Hard against Orin, and three-player Rust Badlands Frontier on Hard with Ibis and Orin. This gives 35 army records. The HQ and strategic powers are separate from the 29 trainable types.

## Version 2.2.0

The AI trained all 29 types across 15 matches. Of the [new specialists](specialists.md), salvage crawlers and minesweepers appeared most often. Four armies trained Eclipse. These trials measure whether the AI uses each role. Human choices and balance across the full map pool still need playtesting.

| Unit | Trained | Armies out of 35 | Lost | Enemies defeated | Capture assists |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hover-raider | 1745 | 35 | 1405 | 275 | 176 |
| Main battle tank | 402 | 34 | 179 | 270 | 39 |
| Flak truck | 341 | 31 | 206 | 137 | 28 |
| Siege artillery | 89 | 19 | 72 | 69 | 2 |
| Patrol gunboat | 298 | 17 | 167 | 95 | 40 |
| AA cruiser | 69 | 21 | 63 | 28 | 2 |
| Stealth submarine | 59 | 29 | 38 | 121 | 1 |
| Dreadnought | 47 | 33 | 38 | 160 | 10 |
| Interceptor | 379 | 35 | 283 | 284 | 0 |
| Assault dropship | 59 | 23 | 43 | 0 | 0 |
| Strike gunship | 522 | 35 | 394 | 543 | 0 |
| Heavy bomber | 38 | 35 | 30 | 43 | 0 |
| Hover engineer | 128 | 35 | 73 | 0 | 0 |
| Leviathan | 7 | 7 | 0 | 240 | 12 |
| Shield carrier | 142 | 35 | 119 | 0 | 34 |
| Behemoth | 11 | 11 | 1 | 127 | 7 |
| Tempest | 7 | 7 | 3 | 98 | 0 |
| Vanguard mech | 68 | 25 | 56 | 48 | 8 |
| Mole | 74 | 28 | 61 | 5 | 5 |
| Salvage crawler | 45 | 33 | 16 | 0 | 1 |
| Mobile fortress | 27 | 19 | 18 | 203 | 18 |
| Kraken | 7 | 7 | 4 | 58 | 0 |
| Ghost sub | 29 | 21 | 16 | 8 | 1 |
| Landing carrier | 14 | 10 | 13 | 15 | 4 |
| Minesweeper | 99 | 32 | 83 | 0 | 12 |
| Phantom | 50 | 26 | 42 | 60 | 0 |
| Valkyrie | 22 | 17 | 18 | 0 | 0 |
| Swarm carrier | 15 | 14 | 10 | 234 | 0 |
| Eclipse | 5 | 4 | 3 | 27 | 0 |

Transports landed 124 passengers across these battles. A repair or a mine cleared can save a squad without adding a defeat or capture assist. A useful next test would compare the same island assault with and without a sweeper.

## Earlier recruiting policy

The rest of this audit records a previous release with the original 17 trainable units.

Previously each idle line bought from its regular rotation as soon as it could. Cheap orders consumed the savings that advanced units needed. Medium and Hard now reserve funds for a missing role when production, power and the field force are healthy. They prioritize an initial bomber and heavy ship, and make room for the preferred flagship as a base matures. Losing the required force or economy releases the reserve. Rivals still need the facility, Tech Core, metal, power and normal production time. The Frontier force cap stays in effect.

Vale favors Tempest, Ibis favors Leviathan and Orin favors Behemoth. For automated seat zero, Iron Dominion and Verdant Collective favor Behemoth, Tideborn favors Leviathan, and Aether Union and Eclipse favor Tempest. A developed Frontier army can also buy a shuttle when it has tanks, air support and an island to contest. Up to two tanks can request a crossing at once. The existing ferry behavior handles loading and landing.

### Paired simulation results

These numbers compare the previous recruiting policy and the new one against the same fixtures. “Armies” counts sides that finished training at least one of that type. These are local simulation results, with no human play history or network telemetry.

| Unit | Trained before | Trained after | Armies before / 35 | Armies after / 35 |
|---|---:|---:|---:|---:|
| Hover-raider | 2,201 | 1,885 | 35 | 35 |
| Main battle tank | 739 | 628 | 35 | 34 |
| Flak truck | 490 | 382 | 33 | 34 |
| Siege artillery | 100 | 119 | 17 | 24 |
| Patrol gunboat | 280 | 310 | 11 | 15 |
| AA cruiser | 41 | 92 | 17 | 23 |
| Stealth submarine | 26 | 59 | 20 | 30 |
| Dreadnought | 10 | 122 | 6 | 34 |
| Interceptor | 447 | 417 | 35 | 35 |
| Assault dropship | 50 | 54 | 10 | 24 |
| Strike gunship | 817 | 562 | 35 | 35 |
| Heavy bomber | 1 | 39 | 1 | 35 |
| Hover engineer | 119 | 128 | 35 | 35 |
| Leviathan | 0 | 6 | 0 | 6 |
| Shield carrier | 176 | 157 | 34 | 33 |
| Behemoth | 0 | 11 | 0 | 11 |
| Tempest | 0 | 6 | 0 | 6 |

Passenger landings rose from 128 to 196. The audit also prints losses, defeats and capture contributions. These measure different kinds of participation. A transport can deploy a squad without scoring a defeat. Several units can share credit for a capture.

All 17 types appeared across the sample. Individual compositions still varied. Tideborn's three seat-zero armies built one Leviathan and one Behemoth. The other leaders each fielded one type of flagship across their three matches. Some commanders built few ships outside their specialty. More heavy units meant fewer cheap units overall. The three maps test roster coverage and leave balance on other maps, modes and skill levels open for further playtesting.
