# Empires 1.2.0 local verification

On December 24, 2026 the native Windows x64 campaign and Theater built with MSVC. No live game was closed or used for testing. All checks below used generated worlds and test saves.

## Campaign rules

- `empires\build.cmd test` checked 720 generated worlds plus regression cases for movement, roads, neutral camps, territory, combat, diplomacy, production, endings and saves. A separate run of check.exe imported a 1.0 Classic campaign and a 1.1 Vast archive containing tanks.
- A city with a governor saved and resumed a partly finished queue. Terraces, a worker, two scout batches and ramparts completed in order across regular turn handoffs. Additional checks cover queue capacity, duplicate buildings, later removals, active cancellation, Rush, repair delays, a full worker tile, reserved colony ore, invalid saves and conquest.
- Gathering checks include a blocked request at zero orders, blocked enemies, repeated sources, overflows at 99, specialist selection, neutral camps, retention of workers and the ability to leave the last defender behind. Road tests check worker projects in both build orders and the cost of a multi-tile route.

## Simulation limits

144 AI campaigns per map size finished. Classic ran 31–111 rounds, Large 35–86 and Vast 35–82. Dominion was the winning condition in 20 Classic, 5 Large and 1 Vast campaign. Winning by conquest on larger worlds remains uncommon. The runs exercise legal orders and outcomes and do not establish competitive balance or usability for people.

## Native interface and package

- `empires\build.cmd` built both executables. Both the build folder and a fresh extraction passed 60 campaign checks with `Empires.exe --verify`. These included double-click training, mixing projects across both production screens, refusing a sixth project, removing queued items, a canceled drag and a successful 23 + 6 gather for one order. The six tiles kept their owner. The worker stayed. The example recreates the reported position in a generated campaign.
- Inspected the rendered queue on both screens and the gathering preview, along with road, worker, camp, attack and diplomacy views. The gathering fixture uses native mouse events. Additional hand testing of mouse targeting at other display scales would be useful.
- `empires\package.ps1 -Check` verified both executables and PLAY.txt against the output folder and ZIP. The extracted files matched. `empires\battle\verify.ps1` passed the extracted Theater on six maps, extreme odds, withdrawal and malformed orders.
- Verified the 1.2 launcher target, working folder and version, archived the 1.1 launcher, rechecked the 1.1 ZIP hash and ran `python tools/package.py --side-by-side --check` for Abner 3.7.0. This is a local candidate.

`Abner-Empires-v1.2.0-Windows-x64.zip` SHA-256

`658b08a401fca22d081727f671d7286934c515682c3079758479f8141f95ec97`
