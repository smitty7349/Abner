---
id: T-041
title: Four-player rooms, team AI and spectators
status: local candidate
milestone: M8
type: feature
risk: high
schema: false
blueprint: [3, 8]
labels: []
---

## Goal

Run a full 3D battle with up to four commanders, human or AI. Allow one invited spectator to watch without commanding an army. Keep private 3.6 duels, shared-army co-op, Fronts and offline play available.

## Plan

Read the shared BUILD-GUIDE 2026.11.2 and GitHub author policy in C:/Users/antho/Abner on nocode. No D:/ or closer guide overrides. ADRs 0001-0020 preserve C++17, Direct3D, Sculta, local profiles and trusted private LAN.

1. Map independent sides and pairs onto existing Frontier starts. Keep AI out of human seats.
2. Give guests independent sockets, seat invitations, readiness, order feedback and filtered views. Keep observation read-only.
3. Show team starts, assignments, scores and spectator controls in the native client.
4. Verify network sessions, simulation, native UI, offline regression, package and shortcut upgrade.

## Acceptance

Four players can use separate HQs or two allied pairs. AI can fill chosen seats. Spectators have their own camera, cannot issue commands and never delay the clock. A disconnected player can reclaim the same army. The release remains local, unranked and separate from career saves.

## Outcome

Built v3.7.0 + a96dd409 alongside 3.6.0 and updated the local Play Abner shortcuts. Six additional socket scenarios and the extracted native client passed. All participants ran on one PC. Separate-machine network checks remain open.

[How to play](../features/private-duels.md) | [Decision](../decisions/0021-private-teams.md) | [Validation](../validation/private-teams.md)
