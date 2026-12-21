---
id: T-032
title: AI scouting and early strategy
status: local candidate
milestone: M5
type: fix
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Keep the computer's responses within the same battlefield intelligence available to the player. Preserve the individual opening and unit preferences of each commander.

## Plan

Checked the full shared build guide 2026.11.2 and author amendment in %USERPROFILE%/Abner on nocode. No D:/ or closer overrides. Decisions 0001-0018 retain C++17 MSVC, Direct3D, Sculta, offline profiles and a separate LAN board.

1. Compare enemy knowledge across sight, radar, sonar, jammers, allied vision and public objectives.
2. Limit live decisions and pursuit to information available to the commanding side. Use earlier battle results to plan proactive scouting and investment, preserving that plan in saves.
3. Test concealed and rediscovered enemies, save continuity and complete matches.
4. Update player instructions and verify the portable Windows candidate.

## Outcome

The Windows x64 candidate is **v3.0.2 + 60caab10**. [Adaptive commanders](../features/adaptive-ai.md) now use per-side results to plan early production and expansion. Medium and Hard commanders can send patrols and spend orbital charge ahead of an advance. Counters require current identification. Anonymous radar returns and decoys can attract scouts. Remote sensors respect friendly jammer coverage. Direct scouts can still identify enemies. Checkpoint format 14 freezes previous results for the duration of a match. Earlier checkpoints remain readable.

## Verification

- [Learning](../../tests/learned_style.h), [combat](../../tests/adaptive_ai.h), Academy, jammer and checkpoint tests passed. Untimed Classic now uses the same 30-minute test budget as the duel matrix and checks the actual winning objective. In a comeback at 18:12 the winning side had only 8.6 points left. Timed matches keep their configured limits.
- All 140 standard and expanded duels and 40 Frontier games passed. The roster simulation used all 29 trainable types across 35 armies. Local profile simulations completed a duel and two-on-two match, plus the first 400 seconds of eight-way and four-on-four Colossal games.
- Audio, host/guest checksums at tick 12,000, four version tests and the native Direct3D client passed. The side-by-side ZIP passed package and checksum checks. Its executable and both player documents matched their sources. The extracted client passed --verify. Isolated install, update from 3.0.1, interruption, backup, restore and rollback passed.
- Human balance and fresh-machine playtests remain open. This is a local Windows build. The running v3.0.1 executable was left in place.
