---
id: T-017
title: Number game updates automatically
status: done
milestone: M1
type: feature
risk: low
schema: false
blueprint: [7,10]
labels: []
---

## Goal
Make each game update identifiable by its release number while keeping the existing eight-character build ID.

## Plan
Read the complete shared build guide 2026.11.2 and author policy at C:/Users/antho/Abner. No closer guide pin or project instructions. Preserve decisions 0001–0010, nocode, uncommitted work, local data and the running game. Use the native Windows build, Sculta, MSVC and Direct3D checks.

1. Replace the fixed version in the Python build helper with a project version record and explicit milestone choices.
2. Record changes only after a successful game build. Retain stable identifiers on identical inputs.
3. Test rollover and failure cases. Check the Windows metadata, deployment and pause screens, and update the build instructions.

## Acceptance
- [x] The update after v0.3.0 is v0.3.1. Future changed builds advance the patch by default.
- [x] Rebuilds of identical inputs and simulation tests preserve the number. A failed compile cannot spend a number.
- [x] Major and minor updates reset the smaller fields. Windows and the game agree.

## Outcome
Installed **v0.3.1 + 21aa1747** locally. The [versioning guide](../features/versioning.md) describes routine and milestone builds. Four Python tests covered increments, milestone resets, invalid records and changed inputs during compilation. A deliberately failed resource compile in an isolated copy preserved v0.3.0. The retry, a second quick build and the Sculta build produced the same v0.3.1 label.

The simulation suite passed without changing the version. The installed executable passed native verification including 18 stress frames. Checked Windows numeric and product versions, title bar, [deployment](../frames/menu.png) and [pause](../frames/version-pause.png) labels.
