# Empires 1.1.0 field armies and expanded worlds

Local Windows x64 candidate, December 24, 2026. [Player guide](../../empires/PLAY.txt) · [Task](../tasks/T-043-field-armies.md)

## Rules and campaign checks

Ran `empires\build.cmd test` under MSVC. Tests passed on 720 generated worlds across the three climates and three sizes. Coverage includes orders, worker projects, mixed forces, counters, training, tactical outcomes, victory paths and recovery from invalid saves. An additional import check with a 1.0 test archive preserved the classic world and converted armies to infantry with one worker per surviving capital.

The rival suite completed 432 campaigns. Each size covers three climates, four lineups, three difficulties and four seeds per combination. Computers issued orders for every nation, with proposals routed to the designated human seat as in the game.

| World | Rounds | Mean | Rival spotted | Worker development | Dominion | Prosperity | Discovery | Influence | Concord | Starfarer |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Classic | 24–89 | 51.8 | 144/144 | 144/144 | 14 | 48 | 29 | 20 | 13 | 20 |
| Large | 31–70 | 49.0 | 143/144 | 144/144 | 4 | 55 | 38 | 19 | 13 | 15 |
| Vast | 36–79 | 51.8 | 143/144 | 144/144 | 0 | 58 | 37 | 11 | 7 | 31 |

All six unit types entered production on each size across the sample. No run reached the Legacy tiebreaker. These runs check viability and rules, and leave competitive balance provisional. On Vast, conquest won zero games. Review the cost of long campaigns and the pace of economic victory with human players before public release.

## Packaged game

Built the campaign and Theater with `empires\build.cmd`. Ran `empires\package.ps1` and its `-Check` mode. Extracted the ZIP to a fresh directory containing spaces and matched both programs and the player guide byte for byte against the staged files.

- The extracted campaign passed 38 checks with `Empires.exe --verify`. These include training and finding deployments, selecting individual troop types, sending a worker to grain, building a farm, cursor zoom, whole-world fit, atlas travel, hotseat handoff, battle results, saving and reloading.
- Inspected rendered images of the capital, training screen, roster, worker project, mixed army close-up and Vast overview. The overview fixture reveals the terrain to verify fit. Normal play retains fog of war.
- The extracted Theater passed `empires\battle\verify.ps1` on six maps, extreme strengths, withdrawal and malformed orders. The strategic figures use shaded Direct2D drawings. The field battles run in Direct3D with their own tactical roster.
- Verified the new launcher target, working folder and product version, the archived 1.0 launcher, the previous Empires ZIP checksum and the original Abner 3.7.0 package check. No live player saves were used.

`Abner-Empires-v1.1.0-Windows-x64.zip` SHA-256

`5bd41062c3b97f0b616bc5781a863409ffeb6601f0edbd1ad2415f3f91255cda`
