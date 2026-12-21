---
id: T-022
title: Command, conquest, facilities and Fronts
status: local candidate
milestone: M4
type: feature
risk: high
schema: true
blueprint: [6,7,10]
labels: []
---

## Goal

Reduce repetitive input, let players maintain armies and operate bases by keyboard, and give specialized units a reason to appear. Carry commanders into longer campaigns and add private multiplayer with local replay and army reports.

## Plan

Checked the full shared guide 2026.11.2 and GitHub author policy at C:/Users/antho/Abner on nocode. Preserve decisions 0001–0013, MSVC, Direct3D, the Sculta pipeline, local work, profile data and the active game. No closer override or D:/ mirror applies.

1. Inspect keyboard conflicts, camera and army behavior. Measure roster coverage and identify missing roles.
2. Integrate shortcuts, formations, officers, faction progression, conquest persistence, orbital support, facilities and Fronts. Extend the readers for earlier saves.
3. Verify UI input and rendering, AI participation, recovery, networking, packaging and upgrade compatibility without publishing.

## Outcome

See [decision 0014](../decisions/0014-command-and-fronts.md), the [command guide](../features/command.md), [leaders and conquest](../features/legacy.md), [orbital command](../features/space.md), [Fronts](../features/link.md) and the [roster audit](../features/roster.md). The in-game Keys page documents the keyboard workflow. The usage report combines the selected profile's army history locally.

## Verification

- MSVC x64 Sculta build **v2.0.0 + 2c122431**. Staged the same inputs with a distinct executable name while the previous game was running. Matched the fingerprint before recording the major version. The previous process stayed open.
- Native scenarios, checkpoint migrations, audio, four version tests and six Sculta tests passed. Standard and expanded runs finished 140 regular and 40 Frontier matches. The roster suite separately completed 15 games with 35 army records and every trainable type represented.
- The loopback test ran two processes for 12,000 ticks. Both finished with checksum 3029611370. No external network or second PC was needed for these tests.
- Direct3D client checks passed on hardware, including keyboard queues, group replacement, visible button bounds and navigation, orbit, facilities and lobby entry. Inspected rendered menus and the small-window factory HUD.
- Verified the ZIP and SHA-256 sidecar. An extracted copy passed the client checks on a fresh temporary profile and matched the installed executable byte for byte by hash. Archive SHA-256 `ab9083a1191a7184eda223e921a5cc793d9c8bb8eba0653a6618bf3c2fb781db`.
- Unsigned local candidate. No publication. Separate-PC play, human balance feedback and a public release review are outstanding.
