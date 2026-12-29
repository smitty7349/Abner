# Empires 1.16.0 validation

26 December 2026. Local Windows x64 candidate for [T-055](../tasks/T-055-empires-sieges.md). See [War mode and city walls](../features/empires.md#war-mode-and-city-walls) for the rules. Tests ran in isolated campaigns.

## Mobilization

- The headless test mobilized two cities in one nation. A developed capital picked tanks for attack while a small undefended town picked infantry for defense. A town with just one space remaining chose a batch that fit. The neighboring nation kept its regular production.
- Work increased in the capital and food stayed nonnegative. An additional test covered a local shortage during a disaster. The test preserved five regular projects, previous work and the city's saved job through two switches, then rushed the wartime batch. A full city held a completed batch, deployed after one troop moved out and stayed within the army limit.

## City defense and veterans

- With three nations and an empty city, every layer of Walls, Bastion and Citadel stopped a land assault. A second army and a third nation could not take the city before the owner had a turn. Delegation and a tactical victory could not bypass the wall. The next attack after the final response turn took the unguarded city. Another trial mustered reinforcements during the response turn and repaired a layer after the fighting stopped.
- Both attackers and defenders progressed from each starting rank up to ten. The suite checked the three trait choices, milestone bonuses, rank cap and absence of a promotion from wall strikes. It also checked transporting veterans, preserving siege state and wartime work, and rejecting incompatible save values.

## Campaigns and saves

- `empires\build.cmd test` passed the rules checks across 1,200 generated worlds. All 432 computer campaigns finished before the round limit. Each victory path won on Classic, Large and Vast. Dominion won 20 of 144 Classic campaigns, 11 of 144 Large and 4 of 144 Vast.
- `rivals.exe --globe` finished three Grand and three Epic campaigns in 60 to 77 rounds. These six wins were for Prosperity, Influence and Starfarer. The simulations demonstrate campaign completion. They leave balance on the larger maps uncertain.
- `check.exe --roster-saves` passed 843 round trips across 15 simulated campaigns and ten prior autosave and archive fixtures from 1.7, 1.12, 1.13, 1.14 and 1.15. New files use format 12.

## Windows build

- Ran `empires\build.cmd` and the native client with `--verify`. All 211 checks passed. Inspected the siege order, incoming warning, city inspector, mobilized cities, paused queue, maximum veteran rank and field guide. The warning kept the city safe without spending credits. The archive restored both mobilization and a partially breached city.
- Ran `empires\package.ps1` and `empires\package.ps1 -Check`. Both executable versions, file contents and the packaged player guide matched the local build.
- Extracted the ZIP into a fresh folder. The packaged client passed 211 checks with an identical report. The packaged Theater executable passed all six tactical maps, extreme odds, withdrawal and invalid orders via `empires\battle\verify.ps1`.

SHA-256 for `Abner-Empires-v1.16.0-Windows-x64.zip` is `5cf864891b0f92a4334824df13db4a850329aae6f2845a3646471fbea480d064`.
