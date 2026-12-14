---
id: T-002
title: Start with one HQ and build an army on the power grid
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [1,2,3,4,5,6,8,10]
labels: []
---

## Goal
Open each match with only the chosen HQ on each side. Every trained unit needs ongoing power. Keep existing units active and pause new production when the grid cannot support it.

## Scope
Both HQ choices, both match speeds, the local AI, the construction and queue interface, regression and client checks, and accurate opening instructions and views. Preserve editable art and the local-only workflow.

## Acceptance
- [x] New matches and rematches grant no buildings or units beyond the two HQs.
- [x] Both players can grow from either HQ using the same commands and prices.
- [x] Living units including passengers use power. Queues protect progress, avoid double spending and resume when supply returns.
- [x] A loss of power cannot disable existing units or permanently prevent rebuilding.
- [x] Queue, power and opening guidance match the game. Both presets pass native and graphics checks.

## Plan
Rechecked full machine guide 2026.11.2 and author policy, working root %USERPROFILE%/Abner. The active guide hash matches the November amendment. No local guide pin or additional project instructions. ADR 0001 covers the native Windows stack and desktop checks. Local unborn nocode branch, no remote heads, no release.
1. Reproduce the current rules and add failing scenario tests for the new opening and grid.
2. Change reset, supply accounting and factory scheduling in src/game.*, src/world.h and src/orders.cpp. Check contested power, cancellations, repeat orders, transport and recovery.
3. Update src/ai.cpp, the deployment and in-game guidance, powered queue status and the actual-client verification path. Test bootstrap and AI matches for both HQs and both rulesets.
4. Verify the build, capture the new game, align the Blender staging and documentation, and record evidence.

## Questions
The player selected HQ only for both sides, ongoing unit demand, and automatic production pauses while preserving existing units.

## Outcome
Rechecked the machine guide 2026.11.2 and November author amendment at %USERPROFILE%/Abner after context recovery. [ADR 0001](../decisions/0001-stack.md) covers local desktop checks. [ADR 0003](../decisions/0003-hq-power.md) records the rules and initial balance decisions. See the [field manual](../features/skirmish.md) and [blueprint v4](../blueprint/v4.pdf).

- The old client started with 20 entities on each side. The initial opening check reproduced the failure. A three-tank order had left the original available power unchanged. The current reset and rematch give each player only their HQ.
- The local Windows build of Abner (local `out/Abner.exe`) passed the complete export, compile and native scenario tests. An idle opponent and AI versus AI reached results with both HQ choices in each speed preset. Verified the first engineer, extractor, reactor, three production buildings and Tech Core in AI expansion.
- Checked multi-factory competition, FIFO among eligible jobs, repeat orders, single charges, refunds, low metal, Tech Core loss, reactor loss, saved progress and automatic resumption. Passengers retain their demand. Units can still move while over budget. A fixed HQ can pay for a nearby reactor with no engineer. A controlled test advanced one job to completion with 1,024 trained units already present. The separate 300-unit scenario ran 240 ticks.
- The hidden Direct3D hardware client exercised mouse and keyboard controls, both HQs, production and recovery, formation orders, offshore construction, beacon capture, the menu and a fresh rematch. The stress frame included 320 added units. Inspected [deployment](../frames/play.png), [fixed HQ](../frames/anchor.png), [factory](../frames/assembly.png), [power wait](../frames/power.png), [offshore rig](../frames/rig.png), [Command Mech](../frames/mech.png) and [map](../frames/map.png).
- Blender source (local `art/Riven.blend`) retains 38 asset roots and 16 packed concept images. The exported model bundle matched the prior one byte for byte. Scene 02 contains two starting HQs, five beacons, twelve unclaimed deposits and four cameras. Scene 03 preserves the old developed layout. Checked both the [home shore](../../art/Home-shore.png) and overview renders.

Local unsigned prototype. Independent review and integration are pending. No remote publishing, branch change, CI or deployment. Unit prices, demand and first-minute pacing need human playtesting. The stress checks establish correctness in the tested scenarios, with no claim about sustained frame rate.
