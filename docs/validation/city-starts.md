# Empires 1.6.0 validation

December 26, 2026. Windows x64, native MSVC C++17. The campaign checks ran in isolated QA folders. No player saves were used.

## Campaign rules

- `empires\build.cmd test` passed the 720-world suite. Founding tests cover all four seats, starting and later technologies, terrain, occupied sites, workers with partially spent builds, existing movement orders, captures and save recovery. The settlement preview showed 15 defense for a new highland city in the native test.
- Route checks cover neutral camps, allied armies, closed borders, hotseat counteroffers, mutual passage, exploration, civilians, fog, guarded land, embargo, war, expiry and peace. The AI offered reciprocal passage in a seeded campaign. An occupation still requires a deliberate attack.
- Bank and Factory checks cover prerequisites, queue order, assistance, rushing, additive effects and damage. The road tests cover conservation in two- and three-city networks, starving cities, interrupted roads, ports, occupied territory, mixed improvements and donor completion dates.
- 432 automated campaigns finished, 144 per map size. Classic took 31–85 rounds, Large 32–75 and Vast 35–70. All used worker projects. The two founding workers reduced hiring demand. No Vast game in this sample queued additional workers. A separate regression removes the workforce in each size and checks that the AI hires replacements. These runs test gameplay coverage rather than human balance.
- Loaded archived 1.0 through 1.5 campaigns. Existing trade routes grant no automatic entry on import. The v7 tests round-trip active agreements, outstanding proposals, both new buildings and production queues. Malformed treaties and projects are rejected. The 1.5 ZIP still matches the [previous checksum](playthrough.md).

## Native controls

The native verifier drove production, research, diplomacy, exploration, city founding, automatic deliveries, war and tactical play. It started from 485 credits and 506 ore on an unguarded field against an opponent with 4 strength. Yielding one field with D and yielding vacant fields with Y both preserved those amounts. In the guarded scenario Brace spent exactly ten credits. Inspected the rendered founding panel, proposals, passage status, production choices, supply screen and free versus paid defense choices.

## Local packaging

Built the campaign and Theater together, then rebuilt the campaign after the last interface changes. Verified the checksum and all three extracted files against the staged copy. Both the built and freshly extracted campaign passed all 134 checks. The extracted Theater passed six maps, extreme odds, withdrawal and invalid orders. Verified the new Play Empires shortcut and its working directory, archived the 1.5 shortcut under Previous versions and verified the separate Abner 3.7.0 package. This release candidate is local.

The test harness uses scripted inputs at the reference resolution. Other DPI settings and extended human play remain unverified.

`Abner-Empires-v1.6.0-Windows-x64.zip` SHA-256

`636fd3090bd973ad1be4626e7aadfc3289bb2d902a83e1122b2766ad1b433d19`
