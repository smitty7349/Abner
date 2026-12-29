# Empires 1.13.0 validation

26 December 2026. Local Windows x64 candidate for [T-052](../tasks/T-052-empires-desert.md). Tests used isolated maps, save fixtures and extracted copies. See [Desert development](../features/empires.md#desert-development) for the player rules.

## Rules and saved games

- `empires\build.cmd test` covered 720 worlds across three map sizes and three climates. Gold appeared on 700 maps and oases on 699. All 80 Vast Arid maps had both. Checks included repeatable generation and exclusion from starting rings.
- Owned gold paid two credits a turn. A mine and road brought the tile to seven credits and two ore until depletion after 42 productive turns. Checks covered disaster pauses, city sites, assignment to one city, oasis farming, trade route limits, raids, solar production, research requirements and keeping roads when replacing projects. Worker Auto and rival choices were exercised.
- `build\empires\check.exe --roster-saves` passed 447 save and reload cycles using archive and autosave fixtures from 1.7 and 1.12 plus nine simulated campaigns. The new slots use version 10. The rules suite also tested invalid headers and incompatible terrain, resources and improvements.

## Computer campaigns

The regular test run and `build\empires\rivals.exe --alternate` each ran 432 campaigns. All 864 produced winners. Each map size saw all six victory paths succeed without the legacy tiebreaker. These simulations check that paths remain achievable. They do not establish equal difficulty for human players.

## Windows package

- Built with `empires\build.cmd` and refreshed the final client with `empires\build.cmd quick`. Ran `empires\package.ps1` and its `-Check` mode.
- Extracted the ZIP into a fresh directory. The extracted `Empires.exe --verify` passed 173 interface and campaign checks including Find desert start, both resource finders, worker orders, cancellation, replacement, combined income and the field guide. Inspected the setup, city works, replacement, district and guide screens.
- Ran `empires\battle\verify.ps1` against the extracted Theater. It passed all six maps, extreme odds, withdrawal and malformed mission checks.

SHA-256 for `Abner-Empires-v1.13.0-Windows-x64.zip` is `2fea41c048390336e01de4343830864c4195389465ed6a5a0005c8849d90f545`.
