---
id: T-037
title: Strategic commanders and optional diplomacy
status: local candidate
milestone: M6
type: feature
risk: high
schema: true
blueprint: [3, 4, 6, 8]
labels: []
---

## Goal

Give solo commanders distinct strategies and let the player negotiate a temporary ceasefire, send resources and coordinate forces during a match.

## Scope

The native battlefield, AI decisions, local checkpoints and scenario tests. Use the existing command panel design, including empty, blocked, cooldown and active agreement states.

## Acceptance

- Eight strategies affect production and objectives while preserving normal costs, visibility and jamming.
- Local results influence later strategies. A loaded battle retains its decisions.
- Optional diplomacy affects actual orders and combat without merging sides or changing how victory is scored.

## Plan

Read the full canonical guide 2026.11.2 and GitHub author amendment in C:/Users/antho/Abner on nocode. No closer guide pin. Decisions 0001-0018 retain native Windows C++17, MSVC, Direct3D, Sculta, offline profiles, local packaging and separate LAN Fronts. This is part of the combined local 3.5 candidate.

1. Extend ai.cpp and the existing per-side deployment lessons. Use public objectives and identified contacts.
2. Add simulation and checkpoint helpers, with checks at targeting, damage and order boundaries.
3. Add the battle panel and Ctrl+D shortcut. Exercise commands, isolation, expiry, AI behavior and save continuity in tests/diplomacy.h.
4. Document the rules and limitations in [Diplomacy](../features/diplomacy.md) and record local verification.

## Questions

None open.

## Outcome

Added eight commander strategies, an optional agreement with one rival at a time, metal transfers, joint attacks, home reinforcements and a link to existing allied orders. The [player guide](../features/diplomacy.md) describes the rules. A 90-second agreement and 180-second cooldown are initial tuning choices. The AI interprets prior unit results from existing journals without storing another career format.

## Verification

The isolated Windows x64 MSVC C++17 simulation build passed the full existing scenario suite. A focused executable also passed [diplomacy tests](../../tests/diplomacy.h), adaptive AI, rival and large map checks. These include eight paid opening choices, learning from measured reports, a hidden reactor, mutual damage prevention, third-party fallout, stasis, transfers, support orders and the checkpoint codec with malformed assignments.

Compiled the [native client check](../../tests/diplomacy_client.h), HUD and input code in an isolated directory. The integrated candidate owns client execution, package validation and wider release review. No publish or merge was performed here. Human balance and agreement timing still require playtesting.
