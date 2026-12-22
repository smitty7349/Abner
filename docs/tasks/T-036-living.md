---
id: T-036
title: Living battlefield and logistics
status: local candidate
milestone: M6
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Give the commander reasons to defend a supply line, rebuild a crossing and react to terrain changed by battle.

## Scope and acceptance

- Artillery and nuclear strikes scar the ground, remove cover and spread fire with the wind. Wrecks obstruct travel until recovered or expired.
- Engineers can span water, restore destroyed bridges and establish temporary crossings. Land routing responds to changes and displaces survivors to a bank on collapse.
- Existing depots and trucks form supply lines. Cutting one affects combat and is visible to the player.
- The battle view shows damage, fires, lit bases, searchlights and weapon light. The player can inspect the logistics network and issue orders.
- Preserve checkpoints, offline play and the existing guided exercises.

## Plan

Checked the full shared guide 2026.11.2 and the November 7 author policy in C:/Users/antho/Abner on nocode. No local guide pin or D:/ workspace applies. ADRs 0001, 0005 and 0014–0018 keep native Windows x64, C++17, Direct3D, Sculta assets, local saves and separate LAN Fronts. This is the 3.2 portion of a single local 3.5 candidate.

1. Integrate field state with Game, terrain cover, navigation, recovery and the 20 Hz combat loop. Extend the checkpoint through a bounded field list.
2. Reuse battle UI and rendering for orders, supply links, bridge decks, damage and lighting.
3. Add focused simulation and save tests in tests/living.h. Check the native build and document the mechanics in [Living battlefield](../features/living.md).

## Outcome

Implemented [living battlefield and logistics](../features/living.md) in the local 3.5 candidate. Existing flak trucks relay depot supplies while retaining their air-defense role. The engineer's position selects the bridge site. The initial limits are 24 sites, 96 concurrent fires and 512 retained craters. The new checkpoint block stores bridge condition, fire timers and scars. The game rebuilds route and supply data on resume.

## Verification

- The isolated MSVC x64 simulation passed the cases in tests/living.h for relay loss, wreck avoidance, island access, bridge travel, expiry, artillery demolition, wind, rain, impact damage, recovery and malformed checkpoint rejection.
- The native Direct3D client passed tests/living_client.h in an isolated runner. Opened Field logistics through Strategic command, placed a pontoon with the keyboard, reinforced it with a click and closed the panel with Escape. Inspected the 1160 × 720 back buffer with night lighting, a damaged factory, a crossing, supply indicators, fires and craters.
- The combined candidate's full suite, package and independent release review belong to the integration task. No public release or multi-PC verification is claimed here.
