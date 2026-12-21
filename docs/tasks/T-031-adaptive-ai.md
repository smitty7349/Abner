---
id: T-031
title: Adaptive commanders and battlefield counters
status: local candidate
milestone: M5
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 8, 9]
labels: []
---

## Goal

Let every computer commander borrow the active player's opening and production habits, then react to enemies its own side identifies. See [Adaptive commanders](../features/adaptive-ai.md) for player controls and limits.

## Plan

Checked the full canonical 2026.11.2 guide and GitHub author amendment at %USERPROFILE%/Abner on nocode. No D:/ or closer overrides. Decisions 0001-0018 retain native C++17, MSVC, Win32 Direct3D, Sculta, offline profiles, separate LAN Fronts and local delivery.

1. Build a bounded deployment snapshot from the active mode and eligible local history. Separate personal and allied production.
2. Apply preferences to building, training, upgrades and deployment. Adapt to confirmed sightings within each side's resources, prerequisites and fog of war.
3. Preserve old profiles and match saves. Exercise per-side scouting, shared production, changing shorelines and raid response.
4. Package a local Windows patch and verify the archive and isolated upgrade path.

## Verification

The Windows x64 candidate is **v3.0.1 + f79012de**. The following checks ran locally against that game source.

- [Style tests](../../tests/learned_style.h) and [gameplay tests](../../tests/adaptive_ai.h) cover mode weighting, older team records, opening choices, mixed enemy types, remembered sightings, defense and allied spending. Scenario checks passed, including checkpoint validation and continuation. Career format 11 and checkpoint format 13 preserve compatibility with earlier input.
- The standard and expanded match suites finished 140 duels and 40 Frontier games. No game ended before ten minutes. The roster simulation saw all 29 trainable types across 35 armies. Eclipse accounted for 34 of 5,405 deployments.
- Additional read-only local profile simulations completed a duel and a two-on-two game. Eight-way and four-on-four Colossal runs covered the first 400 seconds. Player data and simulation logs stay out of the package.
- The desktop client passed the native deployment, frozen snapshot, practice and rendering checks. Audio and the LAN host/guest checksum test passed. Version tests passed. The release executable and player documents matched their extracted copies. The extracted client passed --verify. Isolated setup, update from 3.0.0, interruption, recovery and rollback checks passed.

Human balance testing, fresh-machine checks, publisher signing and public distribution remain outside this local candidate. Simulation coverage alone cannot establish how human the AI feels.
