---
id: T-005
title: Reusable base layouts and unit batches
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [2,4,6]
labels: []
---

## Goal
Place four reactors or a whole base with one map click. Let a builder work as metal arrives. Give each production line a reusable mix of units.

## Plan
Rechecked the full shared build guide 2026.11.2 and active GitHub author policy after context reset at %USERPROFILE%/Abner. No closer instructions or guide pin. ADRs 0001–0005 keep the offline Windows x64 client, C++17, MSVC, Direct3D 11, embedded assets, existing HQ and power rules and nocode branch. The initial push is complete. This follow-up stays local.

1. Preserve existing manual construction. Validate layouts against the same terrain, protected areas, footprint and map rules. Reserve the complete set or reject it.
2. Queue unpaid construction on a mobile builder. Show the preview, queue, remaining costs and cancellation. Use the existing scheduler for mixed production.
3. Save local templates across matches and launches. Verify persistence separately from the player's own file.
4. Exercise the simulation, native controls and full matches. Update the manual and package the verified executable.
5. The player also asked for unit pairs. Link two mobile allies so an escort follows an existing route, stays close during work and can be detached without losing the leader's queue.
6. Extend the Leviathan's existing air services to accept returning aircraft. Carry, repair and relaunch them at its new position.
7. Explain the player's Frontier defeat with live scoring rates and an after-action view of cumulative points, the last lead change and the moment a comeback became mathematically impossible. Preserve the existing 20-minute rule.
8. Show how a roster and selection can reach each base, including ferry crossings, sea approaches and aircraft with zero capture weight.
9. Keep automatic island ferry service, allow direct boarding and one-click pickup, and show seat and drop status.
10. Let players choose a group destination in advance. Hold early arrivals until the batch is ready and announce departure.
11. Show remaining production time, add three tiers to the HQ and every base building and make the cost, gates and ability changes visible. Preserve paid work and power limits.
12. Give the side scoring all five Frontier bases a comeback bonus, with transparent scoring, report and revised catch-up calculation.
13. Stamp the menu, pause overlay, title bar and Windows file metadata with a release and a reproducible build identifier.
14. Rechecked guide 2026.11.2 and the author policy after the next reset at %USERPROFILE%/Abner. Keep the same native client and branch overrides. Explain counters on hover for visible units, add independent land, sea and air attacks for the Leviathan and add dedicated land and air flagships.
15. Rechecked guide 2026.11.2 and the active GitHub author policy at %USERPROFILE%/Abner after context reset. Retain the native Windows build and nocode branch. Show actual sensor and artillery ranges. Add repeatable quantities to custom layouts and exercise a 50-site rollout on a real map.

## Acceptance
- [x] A player can plan and reuse 4, 20, 50 or a custom count of structures. A large layout uses the same placement checks and incremental payments as a small layout.
- [x] Coverage previews track actual tier radii. Verify siege artillery production and attacks in the client.
- [x] One placement schedules four reactors and a builder waits, pays and resumes without further clicks.
- [x] A user-defined base can be used in later matches. Invalid sites and cancellations do not consume unspent metal.
- [x] Mixed batches respect capacity, power and tech rules and split across selected producers.
- [x] Native checks exercise creating, copying and printing layouts, plus saving and printing a custom unit mix.
- [x] Either partner accepts movement orders. Players can see, follow and break the link. Losing one partner releases the other.
- [x] A selected wing can return to a moving Leviathan and launch from the flight deck without changing the power budget.
- [x] A late majority can still lose on cumulative points. Verify the exact score gap, lead changes and reset across matches.
- [x] Island routes and capture estimates use actual map connectivity. An aircraft can fly over any base without contributing capture strength.
- [x] Groups can use idle dropships automatically, or load up to four passengers and specify a landing before pickup is complete.
- [x] A group ordered from the unit batch panel gathers and leaves automatically. Production delays, cancellations and manual orders are respected.
- [x] Queue timing reflects mode, paid progress, pauses and upgrades. Light, Medium and Heavy turrets are successive tiers. Upgrade effects apply to existing buildings in place.
- [x] Frontier awards five extra points per second only while scoring all five bases. The report reconciles bonus and per-base totals.
- [x] Build identification appears in deployment, pause, Windows file details and the title bar.
- [x] Known units show counters without exposing radar-only contacts. All three flagships can engage three different domains at once. Check uniqueness, unlocks, power, groups, saved mixes and transport limits.

## Outcome

Installed and verified local Windows build **v0.3.0 + 55f9564b**. The existing game process kept running. Launch the updated executable for the new controls. This follow-up remains local to the nocode checkout.

- [Layout decisions](../decisions/0006-layouts-and-orders.md), [field manual](../features/skirmish.md) and [blueprint](../blueprint/v7.pdf) document the rules.
- The simulation completed a [50-reactor grid](../frames/rollout.png) in order, with staged funding, and checked every position and the final power capacity. It checked 100 sites per layout, a full 128-order builder and the ordinary 24-order limit. The client preserved 49 positions when [one site had to move](../frames/rollout-fit.png).
- A second process loaded three saved layouts and a production mix from an isolated local folder. The previous file survived a rejected replacement. A separate scenario loaded the older file format.
- Hardware Direct3D checks exercised practice on five maps with both HQs, keyboard and mouse input, batch dispatch, unit pairs, aircraft transport, three flagships, ranges, upgrades, scoring and rematches. A synthetic Frontier result reproduced the reported totals. The exact lead history of the original match remains unknown.
- All 90 simulated duels, six 20-minute Frontier simulations and six Sculta packing tests passed. Human balance and usability playtests remain on the M2 backlog.
