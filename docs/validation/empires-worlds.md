# Empires 1.14.0 validation

26 December 2026. Local Windows x64 candidate for [T-053](../tasks/T-053-empires-worlds.md). See [campaign controls](../features/empires.md) for the player rules. Tests used isolated saves and working directories.

## Geography and orders

- The rules suite passed 1,200 generated worlds across five sizes and three climates. It checks starting resources, land connectivity and the new ocean routes. On Grand and Epic, shortest path searches from four different rows agreed with the distance calculation for every tile. Camera hit testing mapped every tile center back to the original tile.
- A worker crossed the east-west boundary and built a farm while keeping the road. A destroyer completed a lap along the polar sea. Detection across the boundary distinguished a destroyer with sonar from a galley.
- A field capture took two workers and one settler without losing troops, changing the random state or granting a veteran rank. It ended trade and open borders and set both nations at war. The captives could act on their new owner's next turn. Allied and truce-protected targets blocked the order.
- `build\empires\check.exe --roster-saves` passed 833 save round trips across 15 simulated campaigns and archive and autosave fixtures from 1.7, 1.12 and 1.13. The new format uses version 11.

## Computer campaigns

The regular rival suite completed 432 campaigns. All six victory paths succeeded on each of the three original sizes and none required the round limit. `empires\build.cmd globe` ran the rules suite and six longer campaigns. All three Grand and three Epic campaigns saw opponents, improved tiles and finished between rounds 61 and 82. These six games check playability. More campaigns and human playtesting would be needed to judge victory balance on the two new sizes.

## Windows package

- Ran `empires\build.cmd`, `empires\package.ps1` and `empires\package.ps1 -Check`. Verified the ZIP, both executable versions and the player guide.
- Extracted the ZIP into a fresh folder. `Empires.exe --verify` passed 189 checks, including Grand and Epic selection, movement across the date line, the atlas and archive reload, building icons, canceling a declaration of war, wartime capture, opening Review and ending a turn with unused moves in a single click. Inspected the rendered map crossing, campaign setup, building choices and civilian capture prompt.
- `empires\battle\verify.ps1` passed six maps, extreme odds, withdrawal and invalid orders with the extracted Theater executable.
- After packaging, a source cleanup made the icon spacing constants explicit floats to remove MSVC warning C4244. A separate build passed the same 189 checks. Comparing the resource strip across 73 captures showed matching pixels except on the title and result screens. The packaged client retains the implicit conversion.

SHA-256 for `Abner-Empires-v1.14.0-Windows-x64.zip` is `543455e0f27b34914b837c8462ca4f69a3733318401ed73eea7479f43424ded7`.
