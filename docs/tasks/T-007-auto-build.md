---
id: T-007
title: Automatic engineer construction
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [4,6]
labels: []
---

## Goal
Choose what to build and let engineers find sites and share the work.

## Plan
Checked guide 2026.11.2 and the active author policy at C:/Users/antho/Abner. Decisions 0001–0006 preserve native offline C++17, MSVC, Direct3D 11 and local validation on nocode. This follows the player's additional request while testing T-006.

Rechecked the full guide and author policy after context reset. Version, root and overrides are unchanged.

1. Reuse the build rules and quantity controls. Preview the requested number of legal sites near a map location or the HQ, including available ore deposits.
2. Share unpaid work with idle engineers while keeping manual orders, existing jobs and costs intact.
3. Test ordinary and automatic construction, resource waits, cancellation, engineer availability and field controls. Update instructions and verify the installed game.

## Acceptance
- [x] Engineers can automatically place a specified count and type of building.
- [x] Occupied, illegal and reserved sites stay clear. No resources are spent on a rejected order.
- [x] Free engineers can join and manual orders take priority.
- [x] Native checks demonstrate the new controls and the updated executable.

## Outcome

[Auto build](../frames/auto-build.png) accepts 1–100 structures near a chosen location or HQ. Verified 4, 20 and 50 reactors, actual ore deposits, [idle help](../frames/auto-work.png), mixed layouts, opt-out, cancellation and late funding. Unpaid reservations protect friendly plans. A rival can claim the same ground first. Occupancy is checked again before payment.

Verified local Windows build **v0.3.0 + e785f586** with the simulation scenarios, 90 duels, six Frontier matches, six Sculta checks and a hardware Direct3D client run from the installed executable. The running match remained open. See the [field manual](../features/skirmish.md).
