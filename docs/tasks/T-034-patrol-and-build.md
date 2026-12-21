---
id: T-034
title: Patrol lines and resilient construction
status: local candidate
milestone: M5
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Give squads a quick choice between holding a line and patrolling it, automatically engaging valid contacts. Make construction automatic by default with an option to assign a specific builder. Keep working toward the requested build even after the builder dies.

## Plan

Checked the full shared guide 2026.11.2 and author policy at C:/Users/antho/Abner on nocode. No D:/ or closer overrides. Project decisions 0001-0018 retain Win32, C++17, Direct3D, Sculta, local saves and separate LAN Fronts.

1. Extend drag input, order dispatch and HUD in main, orders and hud to give lines distinct hold and patrol behavior. Preserve pan, point patrol, queued commands, fog, target limits and existing camera controls.
2. Trace builder and template orders in game, orders and planner. Preserve unpaid plans and paid sites on death, honor specific assignments and fund replacement engineers through the normal production system. Support cancellation and checkpoint recovery.
3. Exercise the simulation and native client, including save and load, keyboard and pointer actions, fog, eligibility, shortages and repeated casualties.
4. Update the field guide, build the next local patch, verify Windows package and isolated recovery.

## Outcome

Windows x64 **v3.0.4 + 61685f20** adds [sentry posts and patrol routes](../features/skirmish.md#guard-a-line) and [Auto crew construction](../features/skirmish.md#finish-an-interrupted-project). A crew can finish a surviving foundation or carry out an unpaid order after losing the builder. A replacement costs 90 metal and 1 power. The automatic hire applies to the player's construction in single-player battles. Solo orders, lost structures, military losses, practice and LAN Fronts have no automatic hires.

## Verification

- Scenarios passed for patrol turns, fixed posts, weapon readiness, identification, queued orders and inaccessible routes. Construction cases included repeated losses, nearby and distant helpers, explicit assignments, shortages, cancellation, refunds and payment once per site.
- Checkpoint tests covered format 16, prior versions, waiting jobs, paid sites and replacement training. Audio, all four version tests, and LAN host and guest checksums at tick 12,000 passed.
- All 140 duel and 40 Frontier simulations passed. The roster run covered 35 armies in 15 matches.
- Direct3D hardware client checks passed for pan, drag, single and group patrol, stopping, automatic and Solo orders, and HQ retries. Inspected construction at 960 pixels wide and patrol previews and orders at 1440 pixels wide.
- Verified the ZIP checksum and the extracted executable and both text files. The extracted game passed the client checks. The isolated setup test passed install, update from v3.0.3, backup, restore, rollback, interruption and damaged-file checks.
- Local candidate only. The running game was left untouched. Extended human playtesting and testing on a separate machine remain open.
