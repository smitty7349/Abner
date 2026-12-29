# Empires 1.3.0 local verification

On December 25, 2026 the Windows x64 campaign and Theater built with MSVC. Tests used generated campaigns and isolated saves.

## Campaign rules

- `empires\build.cmd test` passed 720 generated worlds and regression scenarios. Separate import cases covered a Classic 1.0 game with surviving armies, a Vast 1.1 game with tanks and a Vast 1.2 game with production in progress. Imported units start ready. Only new saves track wars.
- Exercised independent moves at zero civic orders, splits and merges, fortification, skills, three worker projects, city automation and assistance, settlers, neutral travel, purchases, coastal fisheries, food transfers and the five-slot research queue.
- Checked the three, six, nine and twelve soldier limits, legacy reserves, full cities, reinforcement room, general bonuses, combat counters, rank choices and casualty recovery. Unopposed occupations grant no rank.
- Verified that both sides record the original war round. Human offers require acceptance. Tested a truce at −10 opinion after three rounds, refusal at lower opinion, acceptance after six rounds under embargo and restoring an outstanding offer from a save. Tested provocation by embargo, sabotage and conversion, protected territory and the distinction between human and AI responses.

## Simulation limits

All 432 AI campaigns finished, 144 per size. Classic games took 28–89 rounds, Large 35–83 and Vast 51–85. Dominion won 30, 24 and 7 campaigns respectively. Every training type appeared in the runs for each size, but only 15 Vast games queued artillery. These runs check that campaigns work through to victory. They do not establish competitive balance or replace human playtesting.

## Native interface and package

- `empires\build.cmd` built the campaign and the separate battle program. `Empires.exe --verify` passed 100 checks in the build folder and again from a fresh ZIP extraction. These include the first blocked peace attempt, signing peace through Relations, tactical battle handoff, a twelve-soldier gather, veteran training, turn review, worker orders, solo defense and return to the title.
- Inspected native campaign renders including training, city work, the war and truce screens, veteran choices and the incoming attack prompt. Other display scales still need hands-on playtesting.
- `empires\package.ps1 -Check` compared both programs and PLAY.txt with the folder, ZIP and checksum. A separate extraction matched the three payload hashes. `empires\battle\verify.ps1` passed the extracted Theater on six maps, extreme odds, withdrawal and invalid orders.
- Verified the 1.3 launcher target, working directory and version, archived the 1.2 shortcut and rechecked the 1.2 ZIP checksum. `python tools/package.py --side-by-side --check` verified original Abner 3.7.0. This is a local candidate.

`Abner-Empires-v1.3.0-Windows-x64.zip` SHA-256

`8fe38326420a5e3cd6d2a7488d1d3f2c6d94bffcecd6cb8164bcf755c120089a`
