---
id: T-014
title: Temporary fallout and satellite support
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [3,4,6,9,10]
labels: []
---

## Goal
Show where the ground is hazardous after an impact. Give players a way to reveal an area or support a distant group without moving the camera back to base.

## Plan
Checked the complete shared guide 2026.11.2 and author policy at C:/Users/antho/Abner. No closer guide pin. Preserve decisions 0001–0009, nocode, existing edits, native Win32 C++17, MSVC, Direct3D 11, Direct2D and offline Sculta assets. Leave live games and player files intact.

1. Trace game damage, vision, repairs, power scheduling, camera and input.
2. Add expiring areas and two independent support passes on the simulation clock.
3. Add accessible controls, previews, activation feedback, boundaries and timers.
4. Test gameplay, input and the installed build. Update reference material.

## Acceptance
- [x] A marked area deals damage while occupied, never stacks and expires. Pause and restart behave consistently.
- [x] Recon reveals the area for the requesting side. Repair restores friendly mobile units up to their maximum health.
- [x] The game checks costs, power and cooldowns. Canceling an unplaced pass is free.
- [x] The HUD and both maps reflect temporary effects. Native input, scenarios and simulated matches pass.

## Verification

Installed **v0.3.0 + 42b4961e** locally and ran the native Direct3D hardware checks on the installed executable. The [field manual](../features/skirmish.md#satellite-support) covers activation, cancellation, costs, cooldowns and the effects on passengers. The [full map](../frames/fallout-map.png) shows all three effects on the same location with separate countdowns.

Scenario tests covered entry, exit, shields, overlapping fallout, loss of infrastructure, healing caps, four-player visibility and expiration. Client tests covered camera controls, both maps, pause, rematch and budget changes during placement. All 90 simulated duels, 10 Frontier matches and six Sculta packing checks passed. Only the human player calls satellites, so the automated matches check existing gameplay. Pricing and timing still need human playtesting.
