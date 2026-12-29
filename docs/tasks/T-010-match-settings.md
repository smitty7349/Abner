---
id: T-010
title: Custom match settings
status: done
milestone: M1
type: feature
risk: medium
schema: true
blueprint: [2,3,4,6,10]
labels: []
---

## Goal
Let each local player set the clock, scoring objectives and starting conditions independently for each type of match.

## Plan
Checked the full shared build guide 2026.11.2 and author policy at C:/Users/antho/Abner and verified both again after the context reset. No closer guide pin or instruction files. Decisions 0001–0007 preserve native Windows x64 C++17, MSVC, Direct3D 11, Direct2D, Python, Sculta assets, the nocode checkout and local validation. Preserve previous changes and stay offline.

1. Trace scoring, timing, HQ recovery and profile storage for the six modes.
2. Add validated settings for each player and match type. Keep the existing rules as defaults and read previous profiles.
3. Let players change settings during deployment. Show the active limits throughout play, in the field guide and at the end.
4. Verify custom and default matches, profile persistence, rematches, practice, live controls and screenshots. Update the manual and local build.

## Acceptance
- [x] Each mode has editable, relevant settings and a way to restore defaults.
- [x] Settings affect all sides equally and are fixed during play.
- [x] Time, scores, win conditions and results agree. Practice stays untimed.
- [x] The native client and simulation checks pass.

## Outcome

The [deployment controls](../frames/settings.png) save six [sets of rules](../features/skirmish.md#match-settings) per local player. [Decision 0008](../decisions/0008-match-settings.md) describes the clock, objectives and profile migration. Updated the field manual and [printable blueprint](../blueprint/v9.pdf).

Verified **v0.3.0 + 5b0053f4** from the installed Windows executable. Native input and rendering checks covered all modes, small windows, limits, profile changes, practice, rematches, [separate Siege clocks](../frames/settings-siege.png) and [early Frontier results](../frames/settings-target.png). The simulation verified custom deadlines, target wins, ties, equal point drain at 9,999 points and legacy profiles. All 90 default duels, six Frontier games and six Sculta checks passed.
