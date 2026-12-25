# Empires 1.0.0 | Local validation

2026-12-24, Windows x64. The local package contains Empires.exe, Theater.exe and PLAY.txt. MSVC /W4 with the Windows SDK. The game needs no running server.

## Campaign

- The regression executable checked 240 generated worlds, connectivity, capital access, coordinate picking, legal and blocked orders, economy and research, trade and diplomacy, team control, turnover, battle outcomes, depleted deposits, a governor, worker assignments, independent revolts and recapture.
- Save tests covered random state, hotseat order, active projects, negotiation, identical round trips and rejection of invalid data without replacing the current campaign.
- Tested all six ordinary victory conditions and legacy at the turn limit. In the final 144 seeded computer campaigns the shortest game took 21 rounds, the longest 84 and the mean was 52.54. There were 7 Dominion, 56 Prosperity, 27 Discovery, 26 Influence, 13 Concord and 15 Starfarer wins. This sample combines difficulties, goals and starting conditions. Prosperity was the most common outcome and remains a balance watch item.
- The native campaign test exercised 24 checks including setup, nation choice, governor and workers, research, right-click movement and claims, camera, archive restore, hotseat handoff, a paired computer response, an actual Theater withdrawal and a second completed 3D sortie with result persistence. It also reached a campaign result and returned to Home. Reviewed screen captures of the map, setup, title, guide, research, policies, production, workforce, relations, victory, battle choices and results.
- Early tests found a command-line parsing issue and an exit-time Direct2D resource fault. Used Windows argument parsing and released device resources before COM shutdown. Repeated the complete test and required exit code zero.

## Field command and packaging

The campaign and Theater were built together. After the last campaign changes, rebuilt the campaign and reused the unchanged Theater binary. Confirmed x64 product labels and all three archive members, compared the extracted files with the local build, then ran the integration check from an extracted path containing spaces. The extracted Theater test passed six terrain orders, extreme relative strength, withdrawal and rejection of invalid orders. Confirmed both game shortcuts and independently rechecked the unchanged Abner 3.7.0 package.

Archive SHA-256 `051cbcc8ab883ae57ff3f7e623a142ab6516f6d80f531985307f631da3a8f85a`.

## Scope

One Windows machine, scripted gameplay and computer opponents. No human playtest or independent hardware qualification. The executables are unsigned. Multiplayer passes control locally. There is no matchmaking or remote synchronization. The field defender is computer controlled. The build is silent. A full competitive balance claim would need human tests across starting positions, aims and skill levels.
