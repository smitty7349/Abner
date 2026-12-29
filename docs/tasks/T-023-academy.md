---
id: T-023
title: Commander Academy, campaign, climate and progression
status: local candidate
milestone: M4
type: feature
risk: high
schema: true
blueprint: [1,2,6,7,10]
labels: []
---

## Goal

Teach base setup and every trainable unit through live play. Make openings repeatable by match type. Add longer missions, meaningful weather and terrain decisions, ten skill ranks per branch, individual upgrades and type selection within armies.

## Plan

Checked the shared build guide 2026.11.2 and GitHub author amendment in C:/Users/antho/Abner on nocode. The project uses native MSVC, Direct3D, Sculta, decisions 0001–0014 and local Windows packaging. No closer override or D:/ mirror applies. Preserve the active game, prior edits, local saves and private reference files.

1. Inspect campaign, profile, checkpoint and input boundaries.
2. Implement live training, solo conditions, custom openings and advanced progression using the existing simulation.
3. Exercise the new commands, test old saves, package locally and verify a fresh extraction with an isolated profile.

## Outcome

See [decision 0015](../decisions/0015-academy.md), the [Academy guide](../features/academy.md), [advanced operations](../features/operations.md), [skill and weather reference](../features/career.md) and [selection and upgrade controls](../features/command.md).

## Verification

- Built **v2.1.0 + 2fb92a15** with MSVC x64 and Sculta. The previous executable remained running. Recorded the minor milestone once after checking the staged fingerprint.
- Full native scenarios passed. Checks include all 17 mobile upgrade paths, payment, loading and production, Academy rewards, support scenarios, terrain, conditions, profile plans, command and checkpoint migrations.
- Native Direct3D client checks passed in the workspace and from the extracted Windows ZIP. Exercised commands for all 29 coached lessons, a live AI opening and forced graduation end states, selection across multiple pages, local and map-wide actions and updated campaign UI. The graduation result test advances the clock to the final tick after the AI opens.
- Fronts local host and guest matched on tick 12000 with checksum 3029611370. Four version tests and six Sculta tests passed. The ZIP and checksum verified. Extracted and local game binaries have the same SHA-256.
- Local unsigned package only. Human balance and pacing tests across full campaigns and a separate-PC LAN test remain outside this verification.
