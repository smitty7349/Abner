---
id: T-012
title: Battlefield effects and tactical nuke
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [3,4,6,9,10]
labels: []
---

## Goal
Give battles animated impacts and destruction, plus an expensive single-use ability for late games.

## Plan
Read the full shared guide 2026.11.2 and author policy at C:/Users/antho/Abner and rechecked both after the context reset. No closer guide pin. Preserve the existing nocode branch, working changes, native Win32 C++17, MSVC, Direct3D 11, Direct2D, offline Sculta assets and simulation checks per decisions 0001–0008. Keep the running game and player data intact.

1. Trace damage, visibility, economy and existing animation.
2. Add layered effects and a Tier 3 Tech Core project with a power reservation, countdown and single use.
3. Add deployment controls within the match, warning markers, sound and player guidance.
4. Check resource accounting, cancellation, damage, reset, camera input and rendering. Verify the local executable.

## Acceptance
- [x] Ordinary destruction and the large effect animate distinctly, respect pause and expire.
- [x] The project requires a major investment. Lost power suspends work without losing progress.
- [x] The player can preview the area, confirm or back out. The countdown and location remain visible.
- [x] Simulation and native client checks pass and documentation reflects the controls.

## Outcome

Installed **v0.3.0 + 456c5d33** locally and verified the installed executable with the native D3D hardware checks. All six Sculta pack checks, gameplay scenarios, 90 simulated duels and six Frontier matches passed. Scripted client input covered tier gates, cancel and refund, preview on both maps, panning, warning focus, pause and final impact before the results panel. The AI does not purchase the project. The simulation checks exercise costs, timing and effects directly. Live balance and sound playback still need hands-on testing.

Reviewed [regular explosions](../frames/explosion.png), [the warning](../frames/nuke-warning.png) and [the large impact](../frames/nuke-blast.png) at multiple zoom levels. Updated the [field manual](../features/skirmish.md#tactical-nuke), [controls](../frames/help.png) and [printable blueprint](../blueprint/v11.pdf).
