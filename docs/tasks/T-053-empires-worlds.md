---
id: T-053
title: Circumnavigation and larger Empires worlds
status: local candidate
milestone: Empires 1.14.0
type: feature
risk: high
schema: true
blueprint: [2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Give explorers room to travel around the world. Keep smaller campaigns and old saves playable.

## Scope

Add Grand and Epic sizes with east-west connections and bounded poles. Cover generation, range, camera, rivals, worker orders, saving, guide and local Windows package.

Show building benefit icons on construction choices and queued projects. Make unguarded civilian capture and the declaration of war clear and separate move review from ending the turn.

## Plan

Read the complete BUILD-GUIDE 2026.11.2 and author policy in C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. ADR 0022 governs offline C++17 Empires. Preserve existing work. Check legacy imports, rules, campaign and interface behavior before packaging.

## Acceptance

- Larger lands and seas can cross the date line. East and west are adjacent for movement, vision, combat, borders and roads.
- Players can pan through the seam and jump from the whole map to the correct tile.
- Old worlds retain geography. Large saves and old imports reload with the right tile references.
- All building tiers show their benefits. The map allows a one-click end or a separate review.
- Unguarded field civilians surrender without combat. Peacetime capture requires a deliberate declaration and cannot bypass a truce.

## Outcome

[Empires 1.14.0](../features/empires.md) adds Grand and Epic worlds, building benefit icons and explicit wartime capture rules. End turn finishes immediately and Review checks remaining moves and worker plans. The Windows package passed [local validation](../validation/empires-worlds.md).
