---
id: T-042
title: Abner Empires 1.0
status: local candidate
milestone: Empires 1
type: feature
risk: high
schema: false
blueprint: [3, 8]
labels: []
---

## Goal

Build a separate Windows strategy game with persistent civilizations and optional playable Abner battles. Keep the existing Abner release, career data and launcher intact.

## Plan

Read shared BUILD-GUIDE 2026.11.2 and author policy at C:/Users/antho/Abner on nocode. Existing native C++17, Direct3D, local storage and Sculta overrides apply. No D:/ scope. Build simulation, world, diplomacy, AI, combat handoff, UI, multiplayer and recovery in a separate empires directory.

## Acceptance

A player can develop cities, research technology, negotiate, spy, trade, survive crises and win via different paths. Support local competitive and cooperative seats, independent computer rivals, automatic, delegated and tactical battles. Verify gameplay, persistence, graphics and a separate playable package. Record limitations before handoff.

## Outcome

Abner Empires 1.0.0 is playable in its own Windows folder and ZIP. The package passed native campaign and field checks after extraction. The Abner 3.7.0 package and shortcut are unchanged. Multiplayer is local hotseat. All battles use a computer defender. The unsigned build has no sound. Human playtesting, internet play and wider distribution are outside this result.

[Feature](../features/empires.md) | [Decision](../decisions/0022-empires.md) | [Validation](../validation/empires.md)
