---
id: T-029
title: Colossal battlefields and large armies
status: local candidate
milestone: M4
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Command hundreds of units on a much bigger map. Keep the whole battlefield legible at full zoom, including islands, bases and fleets. Preserve normal battles, power limits, fog of war and existing saves.

## Scope and acceptance

- Keep standard battles working. Offer Colossal maps with up to eight HQs, including 4 vs 4, four pairs and free-for-all.
- Allow direct allied orders and reinforcements. Keep the battlefield reachable behind the HUD and at both zoom extremes.
- Scale flagships with production. Require late-game infrastructure and a dedicated line for experimental units. Give opponents a chance to evade artillery.
- Verify new and legacy saves, local play, the separate LAN test and a portable build.

## Plan

Checked shared build guide 2026.11.2 and GitHub author amendment at C:/Users/antho/Abner on nocode. Decisions 0001 through 0016 retain native Windows MSVC, Sculta, Direct3D, local profile files and separate LAN Fronts. No D:/ override applies.

1. Trace map dimensions, navigation, simulation costs, AI limits and the strategic view.
2. Offer a large original archipelago option for Frontier with power-funded armies. Adapt the camera, strategic symbols, rendering, navigation, AI and saves.
3. Check travel, starting resources, larger formations, a populated battle, native UI, saved games and local packaging.

## Outcome

Local v2.3.0 + 75496ebb adds [Colossal Frontier](../features/skirmish.md#colossal-frontier) with twelve 1,152 x 1,152 maps. Up to eight HQs share or contest the map. F8 visits allied HQs, Ctrl+F8 requests help and Shift+F8 pauses new allied orders. Right-click orders pass through ordinary panels. M shows the full map and End clears it even for a single unit.

[Experimental production](../features/army.md#experimental-factory) includes the permanent conversion, Skyfall artillery and Bastion shield tanks. [Decision 0017](../decisions/0017-colossal.md) explains the team, factory and save choices. This is a local Windows candidate. No public push or distribution.

## Verification

- The full simulation suite passed, including mirrored ore and shoreline access, team capture and scoring, ferry routes, factory slots, power and infrastructure gates, pending salvos and older saves.
- A [full headless 4 vs 4](../ROADMAP.md#a-measured-4-vs-4-match) on Verdant Delta completed 48,000 ticks and peaked at 601 live trained units. See the proposed release plan for the test conditions and limitations.
- A separate stress run issued 800 movement orders in a populated simulation. The native Direct3D suite rendered an eight-side fixture with 800 mobile units using forced visibility. These are distinct checks. End-to-end frame rates in a contested eight-HQ battle still need player testing.
- Verified corner orders, HUD toggle, close zoom, ally support, factory conversion and mixed production shortcuts. Reviewed deployment, team controls, regular and converted factories, strategy map and results captures.
- Local Fronts host and guest matched at tick 12,000 with checksum 3174979210. Four version tests and six Sculta pack tests passed.
- Verified the portable ZIP checksum and all three files byte for byte. The extracted client passed the Direct3D suite. Future playtesting should check resource sharing, long-range artillery balance and large formations on narrow routes.
