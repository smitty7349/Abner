---
id: T-024
title: Orbital supply pods in open terrain
status: local candidate
milestone: M4
type: feature
risk: medium
schema: true
blueprint: [1, 2, 3, 4, 6, 9, 10]
labels: []
---

## Goal

Give an army a reason to scout the empty parts of a battlefield. Offer free reinforcements or metal even without an established economy.

## Scope and acceptance

- Keep the first deployment HQ-only. Put public, finite rewards outside established objectives. Use the same rules for each side.
- Show contents and collection instructions in battle and on the existing orbital chart. Respect power reservations, terrain and unit eligibility. Never pay twice.
- Preserve collected rewards and live pod state across saves. Keep old saves, practice, Academy and Fronts compatible.

## Plan

Checked full shared guide 2026.11.2 and GitHub author amendment at C:/Users/antho/Abner on nocode. Decisions 0001 through 0015 govern native MSVC, Sculta, Direct3D, local Markdown tasks, Windows packaging and offline saves. No project guide mirror or D:/ override applies.

1. Check the existing orbital chart, AI, pickup and save paths. Use the native battlefield and chart as the design reference.
2. Extend the solo simulation in supply_pods.cpp and the checkpoint reader, then wire the map, shortcuts and notices into the native client.
3. Cover map fairness, collection, old saves and controls with simulation and Direct3D checks. Verify the local package and update the field guide.

## Outcome

Local Windows build **v2.1.1 + d9de150b** adds [free supply pods](../features/space.md#free-supply-pods) in new solo matches. The first drop lands at 00:45 and new waves follow every four minutes. No station or waypoint is needed. Checkpoint format 7 keeps claimed and contested pods. Restored earlier battles keep drops off.

- Native scenarios passed, including four waves across 25 maps with two layouts each, contested claims, a live scout, simultaneous gifts, blocked landings, power reservations and checkpoint round trips.
- Read-only review identified one order issue. Wide formations and clicks on the edge of a zoomed-out pin could miss the pickup. Surface and minimap clicks now use the pod center and assign one reachable group member. The Direct3D client checks passed after the change. Inspected chart, field, arrival and small window captures.
- Fronts loopback matched on tick 12000 with checksum 3507066252. Four version checks and six Sculta tests passed.
- Built to a staging path while Abner was open. Recorded the version after checking the input fingerprint. Packaging and checksum verification passed. The extracted Windows executable matches the tested candidate byte for byte.

This is a local unsigned package. Balance against human play still needs observation, particularly the choice between a free scout and 150 metal at the power limit.
