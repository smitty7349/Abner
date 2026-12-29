---
id: T-026
title: Specialist units and battlefield experience
status: local candidate
milestone: M4
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 4, 6, 9, 10]
labels: []
---

## Goal

Expand the playable roster and make it worthwhile to rescue veterans, mix forces and fight over wrecks.

## Plan

Checked the full shared guide 2026.11.2 and GitHub author amendment at C:/Users/antho/Abner on nocode, including after context reset. Decisions 0001 through 0015 govern native MSVC, Sculta, Direct3D, local Markdown tasks, Windows packaging and offline saves. No project guide mirror or D:/ override applies.

1. Preserve previous production slots, Academy IDs and player progress.
2. Connect twelve specialist roles to normal orders, training, AI, formations, recovery, deception and veteran progression.
3. Verify simulation, saves, lessons, graphics and a portable local build.

## Outcome

Local unsigned **v2.2.0 + 50f00223** includes [twelve specialists](../features/specialists.md), six formation bonuses, seven crew ranks, veteran expeditions, deception, rescue, wreck salvage, rebuilding, derelict recovery and vehicle capture. New meshes are built in the native renderer. Sculta supplies the existing art pack. Drone flights and miniature submarines follow their carriers. Eclipse is a high-altitude airfield unit, also available from orbital command. Fronts retains its separate rules.

The [Academy](../features/academy.md) covers 29 trainable units in 42 exercises. Existing wins keep their IDs. Career version 6, D3 expeditions and checkpoint format 8 preserve the expanded records while accepting previous saves.

## Verification

- Native scenarios passed, including specialist orders, formation boundaries, jamming, power recovery, saves, drone losses and crew promotions.
- The [roster audit](../features/roster.md) recorded all 29 types across 15 AI matches and 35 armies. Human balance testing is still open.
- The verified Windows executable and the extracted package both passed Direct3D checks, all production shortcuts, the eight-passenger landing, Academy controls and 18 stress frames. Reviewed captures of the landing, production panel, batch editor, field manual and orbital chart.
- Fronts host and guest both reached tick 12000 with checksum 4078177996 in a local test. A separate-PC playtest remains open.
- Four version tests and six Sculta tests passed. Windows package verification, SHA-256 and all three extracted file comparisons passed.
- The build, portable ZIP and checksum remain local.
