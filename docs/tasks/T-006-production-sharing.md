---
id: T-006
title: Share waiting production with new factories
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [4,6]
labels: []
---

## Goal
When a new matching production building finishes, let it help clear a backlog without making the player cancel and reissue orders.

## Scope
Land factories, naval yards and airfields, including saved mixes and groups sent when ready. The HQ and the Leviathan keep their separate queues.

## Plan
Checked the full shared guide 2026.11.2 and active author policy at C:/Users/antho/Abner. No closer instruction files. Decisions 0001–0006 preserve the offline Windows x64 client, C++17, MSVC, Direct3D 11, Direct2D, local task files and nocode branch. Keep prior work intact and this follow-up local.

1. Check the existing scheduler, group slots, rally orders, timers and resource reservations.
2. Share waiting orders during simulation ticks. Keep current builds and existing reservations in place. Preserve production groups and exclude incompatible routes.
3. Give players a visible sharing control and explain when it runs. Verify the HUD, unit counts, costs, pauses and group dispatch in native client and simulation tests. Update the manual and executable.

## Acceptance
- [x] Newly completed or idle buildings start eligible work automatically when metal and power allow it.
- [x] Work stays with the same side and building type. Existing progress and repeat orders are preserved.
- [x] Group dispatch, rally points, cancellation and sharing controls work after a transfer.
- [x] Native client and match suites pass and the local executable carries the updated build ID.

## Outcome

[Two factories](../frames/sharing.png) split ten jobs evenly. Checks covered active progress, one-time charges, shortages, land and water connections, Repeat, cancellation, original rally routes and dispatch groups.

Verified local Windows build **v0.3.0 + e785f586** with the simulation scenarios, 90 duels, six Frontier matches, six Sculta checks and a hardware Direct3D client run from the installed executable. The running match remained open. See the [field manual](../features/skirmish.md).
