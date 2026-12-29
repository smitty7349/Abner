---
id: T-019
title: Commander Career and World Conquest
status: done
milestone: M3
type: feature
risk: medium
schema: true
blueprint: [1,2,3,4,5,6,7,8,9,10,11]
labels: []
---

## Plan
Check the complete canonical 2026.11.2 guide and author amendment at C:/Users/antho/Abner. Preserve nocode, existing edits, native MSVC and Direct3D 11, local profiles and Sculta, per decisions 0001–0011. No D:/ guide copies apply. No external account or publishing changes.

1. Give each profile a career with XP, ranks, skills, unit records, achievements, rolling daily and weekly challenges, appearance choices and prestige. Keep base skirmish rules available.
2. Add elective advanced openings, nearby formation bonuses, veterans, elite missions, new weather, seeded maps and rival personalities. Connect 25 territories through offensive and defensive turns with independent rivals, discoveries and a final stronghold.
3. Resume active matches from local checkpoints. Add interactive historical battle summaries and animated promotions.
4. Add shared crew orders and nearby engineer efficiency to every mode. Add crystals and biomass to career and conquest. Test collection and use for players and AI.
5. Check native UI and simulation, saves and migration, generated maps, replay and conquest. Update documentation, version and verify portable package.

## Acceptance
- [x] Completed games and qualified losses reward real progress independent of difficulty or money.
- [x] Deployed abilities, formations, replay and world decisions can be seen in actual play.
- [x] Engineers split selected posts and shared construction quantities. Nearby crews build and repair faster. New stocks and training boosts survive a checkpoint.
- [x] Test older profiles, isolated checkpoints, balance, input, motion settings and the packaged release.

## Outcome

Prepared **Abner v1.1.0 + 6ca8c98d** locally for Windows x64. Press **R** at Home for career and **J** with hover engineers selected for crew orders. See the [career guide](../features/career.md), [quick start](../PLAY.txt), [release notes](../RELEASE.txt) and [blueprint](../blueprint/v17.pdf). History is a sampled map summary. Each profile retains one manual checkpoint.

## Verification

- The native gameplay suite passed with older profile formats, resource and crew orders, checkpoint recovery, generated maps, weather, world progress and campaign regression checks. Standard simulation runs passed 90 base duels, 50 expanded duels, 10 base Frontier and 30 expanded Frontier matches.
- Repeated eight Hard career and conquest simulations at levels 1 and 50 with weather. After adjusting collection and AI spending, all four shorter matches saw upgrades without hitting either stockpile cap. All four 20-minute matches reached the crystal cap and three reached the biomass cap on at least one side. Human playtesting remains open.
- MSVC built the Sculta game without warnings. Gameplay, audio, six Sculta pack tests and four version tests passed. Both the staged executable and a fresh extraction passed hardware Direct3D checks including crew tasks, local save and restore, career history, conquest and 18 stress frames.
- Verified the three-file portable archive `out/Abner-v1.1.0-Windows-x64.zip` and its SHA-256 `1fb26860a4cb7d0c1f3c5d0ab2e66ab39f505c3e07c7f60ce896bd3af6784a00`. The local package is unsigned. Nothing was published.
