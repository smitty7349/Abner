---
id: T-008
title: Resume unfinished buildings
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [4,6]
labels: []
---

## Goal
Send an engineer back to a partly built structure without paying again or losing progress.

## Plan
Checked shared guide 2026.11.2 and active author policy at C:/Users/antho/Abner. Decisions 0001–0006 preserve offline C++17, MSVC, Direct3D 11, Direct2D and local verification on nocode. This request extends T-007.

1. Check how construction, order replacement and cancellation affect a paid site.
2. Expose resuming from the site panel, the engineer and the matching construction tool. Allow idle helpers to find abandoned sites while preserving queued assignments.
3. Verify the controls and the simulation, including replacement after a loss, and update the manual.

## Acceptance
- [x] A player can return to the footprint and continue from the previous percentage for no extra metal.
- [x] Automatic help respects existing orders, ownership, opt-out, fixed HQ projects and distance.
- [x] Native controls and tests cover an interrupted project through completion.

## Outcome

A factory [paused at 26%](../frames/resume.png) with six metal left. The native check exercised Resume build, the [matching footprint](../frames/resume-menu.png) and a right-click by a second engineer through completion without another charge. Simulations checked worker loss, replacement, team, range, paired units, current and future orders and fixed HQ construction.

Verified local Windows build **v0.3.0 + e785f586** with the simulation scenarios, 90 duels, six Frontier matches, six Sculta checks and a hardware Direct3D client run from the installed executable. The running match remained open. See the [field manual](../features/skirmish.md).
