# Empires 1.17.0 local validation

Tested the Windows x64 build on December 26, 2026. This covers [campaign outcomes and the ship and aircraft redesign](../tasks/T-056-empires-outcomes.md).

## Outcomes and saves

- `empires\build.cmd test` passed 1,200 generated worlds and the simulation suite. The final-step fixtures completed all five paths from each of four seats on each world size. Research completion, high balances and building counts alone left play active. The tests checked interruptions, a lost capital, accelerated travel, capture of culturally gained land, peace proposals, warnings and a round-limit draw.
- `build\empires\check.exe --roster-saves` passed 836 save round trips across 15 computer campaigns and 12 imported autosave and archive fixtures from 1.7, 1.12, 1.13, 1.14, 1.15 and 1.16. New saves use format 13. Older completed campaigns retain their results. Earlier files lack records of how territory was acquired, who initiated an active pact and how many turns a condition was satisfied.
- Tests cover 20 land, 12 naval and eight aircraft projects. Naval and air unit balance and training requirements remain unchanged.

## Campaigns

Each row below contains 144 complete simulated campaigns with the final thresholds. The six wrapping-world runs use `build\empires\rivals.exe --globe` separately.

| World | Dominion | Prosperity | Influence | Concord | Starfarer | Draw | Rounds |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Classic | 27 | 32 | 22 | 41 | 22 | 0 | 15–115 |
| Large | 21 | 35 | 29 | 32 | 27 | 0 | 11–118 |
| Vast | 7 | 36 | 21 | 42 | 36 | 2 | 18–120 |

Grand yielded two Concord victories and one draw. Epic yielded one Starfarer and two Influence victories. The simulations establish reachability. The sample on wrapping worlds is small and Dominion was less frequent on Vast. Human match balance remains an open question.

## Art and packaging

- Built the client and Theater with MSVC. Inspected native captures of the mixed fleet, docked and embarked aircraft, F4 previews, targeting, victory progress and draw results. The fleet scene places all 12 designs together on visible test water. Aircraft previews sit beside the cards to leave the order names readable. Deployed carriers show one parked aircraft for each occupied slot.
- Ran `empires\package.ps1` and `empires\package.ps1 -Check`. Both executable versions, the player guide, folder contents, archive contents and checksum matched.
- Extracted into a new directory. The packaged game passed all 214 checks via `--verify`, matching the local report byte for byte. The packaged Theater passed all six tactical maps, extreme odds, withdrawal and invalid orders via `empires\battle\verify.ps1`.

SHA-256 for `Abner-Empires-v1.17.0-Windows-x64.zip` is `632feb03ca409897fad82b5621cc5798cd342b35b6332929b644fb69c9a998cb`.
