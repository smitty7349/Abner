---
id: T-040
title: Private 3D duels
status: local candidate
milestone: M7
type: feature
risk: high
schema: false
blueprint: [3, 8]
labels: []
---

## Goal

Let two humans take separate HQs on the existing private network and make starting a match simpler. Keep shared co-op, Fronts, saved games and offline play working.

## Plan

Read shared BUILD-GUIDE 2026.11.2 and GitHub policy in C:/Users/antho/Abner on nocode. No D:/ or closer overrides. ADRs 0001-0019 retain C++17, Win32 Direct3D, Sculta assets, local profiles and opt-in private LAN.

1. Test host-owned rules, separate economies, fog, victory and order ownership.
2. Offer a private invitation, map preview, ready lobby, shared control scheme and reconnection.
3. Verify co-op and two-seat duels over local sockets, native rendering, playback and packaging.

## Acceptance

Both players agree on the map and rules before the clock starts. Neither can spend the other's metal. A dropped link stops the duel and a rejoining guest resumes the same HQ. The host and guest can exit to their own offline game with career and save data unchanged.

## Result

Local Windows candidate **v3.6.0 + 93124093**. [Player steps](../features/private-duels.md), [room decisions](../decisions/0020-private-duels.md) and [verification](../validation/private-duels.md). The packaged build passed Direct3D and single-PC loopback checks. The [shortcut library](../features/play-abner.md) keeps the previous version accessible. Play on separate PCs remains unverified. No public deployment.
