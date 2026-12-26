# Empires 1.5.0 campaign playthrough

December 26, 2026. Windows x64 with MSVC. All campaigns used isolated QA directories. The original game and personal save folder were left alone.

## Playing the native client

I used a local input script in a copy of the native verification entry point to issue keys and map clicks, inspect the rendered screens and follow the campaign state. The script used normal commands and unmodified game rules. I replayed both outcomes after the gameplay changes. The committed verification suite also sets up specific states to test edge cases.

### Four nations, Medium, Large, seed 51703

1. Play Tideborn with independent opponents. Queue Terraces, a Settler, Infantry and Ramparts. Turn on automatic workers, send the scout exploring and fortify the capital guards.
2. In the 1.4 baseline, the two-infantry batch stopped at 20 work with two guards in a three-slot garrison. The UI offered Rush 0. On round 14 in 1.5, **C** showed Brinefall at 2/3 with the instruction to move one troop out. Send the settler east to hex 196, acquire the land, found Seaward and send a ranger as escort. Train a worker and enable the governor at Seaward.
3. The paid infantry arrived at Brinefall on the handoff. The city began round 15 with three guards and seven work already applied to Ramparts. In a separate run **G** during review fortified all fully ready troops and left the worker and scout available for their own orders.
4. Leave the remaining defenses as they stand, accepting incoming attacks with **D**. Verdant invaded in round 32, took Brinefall in round 45 and eliminated Tideborn. Meridian finished the colony ship in round 51. The original result obscured the loss. The new screen identified both events and showed Verdant's larger legacy score separately. A second branch exercised **Y** on empty ground.

### Two nations, Medium, Large, seed 51703

Keep Tideborn and Verdant. Use high taxes, trade, a second settler and city governors. Found Tern Bay on hex 334 in round 20. The settler reported six open neighbors, port potential and the remaining fog. Reinforce the city. Defend through attacks starting in round 31. Negotiate peace in round 38, send aid, resume trade, then renew peace in rounds 46 and 54. The round 45 map showed one round of protection remaining. Tideborn won Prosperity in round 60 with three cities and 2,984 credits against a 2,940 target. Verdant was at 85 percent Influence and led on legacy. The campaign correctly ended on Prosperity.

## Rules and saves

- `empires\build.cmd test` passed 720 generated worlds, the existing campaign rules and added checks for deployment, visible settlement sites, partial space projects, rival warnings, militia and brace forecasts, elimination records and save recovery.
- The rival suite completed 144 campaigns per map size. Classic took 33 to 77 rounds, Large 34 to 78 and Vast 39 to 76. These 432 simulations check completion and coverage. They cannot establish balance across all human strategies.
- The checker imported 1.0 through 1.4 test saves, including an active exploration order from 1.4. The new campaign and manual slots use format 6. Old saves lack the earlier capture history, so older eliminations can only be reported as having no remaining cities.

## Native client and local package

- Built both programs using `empires\build.cmd`. Rebuilt the campaign with `empires\build.cmd quick` after a final copy edit. The native `--verify` suite passed 123 checks from the build directory and 123 from an independent ZIP extraction. Checks include opening the stalled queue, issuing guard orders, forecasting defenses, opting into empty-field handoff, checking an expiring pact, viewing older messages, reopening the result and confirming a replay.
- Inspected rendered views of city alerts, queue details, review, solo defense, victory progress, an expiring treaty and both campaign results. These were scripted input runs at the reference resolution. Physical input comfort, other DPI settings and longer human play sessions still warrant testing.
- Verified `empires\package.ps1 -Check`, SHA-256 and all three extracted payloads against the staged folder. The extracted Theater passed `empires\battle\verify.ps1` on all six maps plus extreme odds, withdrawal and invalid orders.
- Verified the new launcher target and working directory. Moved the 1.4 shortcut to Previous versions. Its target passed all 108 checks in a separate working directory. Its original game folder and ZIP are preserved. The [1.4 checksum](terrain.md) matched. `python tools/package.py --side-by-side --check` verified Abner 3.7.0 separately. This is a local build.

`Abner-Empires-v1.5.0-Windows-x64.zip` SHA-256

`ea00964a64606f37eededfdffc2f1e1f4485d9a76f121c53c46b7bba5780744f`
