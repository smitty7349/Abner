---
id: T-009
title: Player profiles and automatic openings
status: done
milestone: M1
type: feature
risk: medium
schema: true
blueprint: [3,4,5,6,8]
labels: []
---

## Goal
Let a player reuse their own early economy across maps and keep full control over the rest of a match.

## Plan
Read the full shared guide 2026.11.2 and author policy at C:/Users/antho/Abner and rechecked both after the context reset. No closer instruction files or local guide pin. Decisions 0001–0006 preserve offline Windows x64 C++17, MSVC, Direct3D 11, Direct2D, the local nocode checkout and native validation. Keep all previous work intact. No hosted identity, service, dependencies or publishing.

The user confirmed three HQ trainees, four extractors and four reactors as their personal example, then a saved base layout. Other players can choose or learn different openings.

1. Review the economy, planning, existing local storage and match lifecycle. Record the local data and player controls.
2. Implement an economy opening and learn a personal order from manual play. Adapt site selection to actual map deposits and existing work.
3. Expose a clear preview and controls for starting and stopping automation. Keep manual orders and the existing start available.
4. Exercise resource waits, profile isolation, switching, saving, restarts, different maps and HQ types, and native controls. Run match and client suites, update the manual and verify the installed build.

## Acceptance
- [x] A local profile remembers an opening based on the player's own choices.
- [x] The example opening prioritizes close ore, then power and expansion before building a base.
- [x] Orders use normal resources and available engineers, preserve manual work and can be stopped.
- [x] Native client, local file and simulation checks pass.

## Outcome

[Player profiles](../features/skirmish.md#player-profiles) support one-time and automatic starts. An isolated three-process Windows test verified saving, loading, replacement, and rejection of invalid files. Native checks exercised [deployment](../frames/profiles.png), [in-game progress](../frames/profile-auto.png), learned orders, automatic learning at five minutes and stopping. No test used the player's local data.

The simulation covered all five maps with both HQs, manual work, active and interrupted projects, normal costs, layout placement, missing layouts, and replay without duplicates. A separate run against active opponents completed the opening and a sample factory, airfield and depot layout in all 30 map, HQ and difficulty combinations.

Verified Windows build **v0.3.0 + 96634278** with the installed Direct3D client, the scenarios, 90 duels, six Frontier matches and six Sculta checks.
