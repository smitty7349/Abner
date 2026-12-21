---
id: T-013
title: Selectable Frontier outposts
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [3,4,6,9,10]
labels: []
---

## Goal
Let players choose five, ten or twenty capture locations on Rust Badlands and Verdant Delta.

## Plan
Checked the complete shared guide 2026.11.2 and author policy at C:/Users/antho/Abner. No closer guide pin. Keep decisions 0001–0008, nocode, existing edits, Win32 C++17, MSVC, Direct3D 11, Direct2D and offline Sculta assets. Maintain compatibility with existing profiles and preserve running matches.

1. Verify the blast rules and follow the five existing objectives through map generation, orders, AI and scoring.
2. Add a Frontier profile setting and mirror the new locations. Keep the five original objectives in normal play.
3. Adapt deployment, map controls, capture indicators and the results breakdown.
4. Check old profiles, both maps and all counts. Check native screenshots and the installed binary.

## Acceptance
- [x] A saved choice of 5, 10 or 20 is visible at deployment and during a match. Older profiles default to five.
- [x] The last outpost is playable through HUD, map, minimap and group orders. The AI can compete for new sites.
- [x] The sweep bonus, target limits and score history match the active count. The results cover each location.
- [x] Existing duel modes and practice keep their five locations. Native client and simulation checks pass.

## Verification

Installed **v0.3.0 + ee350ed3** locally and reran the Direct3D hardware checks against the installed executable. The current session stayed open. The scenarios, 90 simulated duels, 10 full Frontier matches and six Sculta packing checks passed. The two larger maps use the same scoring rules. Tests cover naval access to E and F, every ore deposit, protected ruins, AI captures, profile migration, defaults, rematches and the final lead calculation. The automated runs leave balance with human players for M2.

Checked [deployment](../frames/outposts-menu.png), [Rust Badlands](../frames/outposts-map.png), [Verdant Delta](../frames/outposts-delta.png), [simultaneous alerts](../frames/outposts-alert.png) and the [four-player report](../frames/outposts-score.png). The full map with extra sites hides detailed selection panels until zoom-in so the letters remain accessible. Verified direct and planned group orders to T and all six destinations on a [Ctrl + right-drag line](../frames/formation.png). See the [field manual](../features/skirmish.md#match-settings) and [decision 0009](../decisions/0009-frontier-outposts.md).
