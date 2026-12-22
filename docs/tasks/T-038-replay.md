---
id: T-038
title: Battle review
status: local candidate
milestone: M6
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Store versioned full 3D skirmish playback, seek with local fog or side views, evaluate density and efficiency, and let the commander branch into practice without granting progress.

## Plan

Read shared BUILD-GUIDE 2026.11.2 and author policy at C:/Users/antho/Abner, branch nocode. No D:/ or closer overrides. ADRs 0001-0018 establish native Windows, C++17, Direct3D, Sculta, local profiles and separate LAN Fronts.

1. Isolate temporary battle state and protect existing profile files. Build on the validated checkpoint codec.
2. Connect controls to player-visible menus and the real 3D simulation. Preserve normal mouse navigation.
3. Exercise matched builds, unsupported input and normal game regression tests. Package an integrated local Windows candidate beside 3.0.4.

## Outcome

Added per-profile compressed battle recordings, 3D review, seeking, side visibility, heatmap, unit and cost analysis, a next-loss jump and practice takeover. Matching builds are required. Practice has no XP rewards. See the [player guide](../features/strategic-command.md).

## Verification

The [3.5.0 candidate checks](../validation/strategic-command.md) cover the native client, scenarios, automated matches, co-op loopback, packaging, update and rollback. Physical two-PC play and extended balance tuning remain open.
