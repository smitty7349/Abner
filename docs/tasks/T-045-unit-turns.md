---
id: T-045
title: A move for every unit
status: local candidate
milestone: Empires 1.3
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Every soldier and worker gets a chance to move on its owner's turn. Make it easy to find the remaining groups and finish a turn deliberately.

## Plan

Checked BUILD-GUIDE 2026.11.2 and author policy in C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. Keep ADR 0022's separate C++17 Windows campaign, Direct2D atlas, local saves, 3D battle application and side-by-side packages.

Track spent movement per unit type through splits, merges, battles and saves. Keep civic orders separate. Add an end-turn review and shortcuts to cycle through ready troops or workers and hold positions. Apply the same movement rules to rival nations.

## Acceptance

Move more groups than the civic order limit, including different types on one tile. A moved unit cannot move again after joining another force or reloading. Skip idle units explicitly or review their locations before a turn ends. Test a fresh turn, hotseat handoff, AI play, save upgrade and packaged Windows game.

## Expanded scope

Separate each worker's movement and three project charges from civic orders. Support adjacent improvements, construction help and opt-in automation driven by city jobs. Give each troop type a tactical option. Permit civilian and troop travel across unclaimed ground without appropriation. Assign land to cities, expose local yields and allow food transfers. Require a trained settler for each new city. Check official strategy game changes and public usability feedback for relevant improvements to discovery, growth forecasts and resource allocation.

## Turn prompts and research

Keep fortified military groups out of reminders until manually released or moved. Center the camera on ready units. Pause solo AI attacks before resolving combat, offer a defense choice, and resume without refreshing the opponent. Give national research five ordered slots with prerequisite checks and saved progress.

## Coast, diplomacy and veteran rewards

Associate inshore water with the owning city, allow early worker fisheries, and keep ports gated by navigation research. Show persistent wars with named opponents until peace is agreed. Let surviving armies choose attack, defense or casualty recovery after victories, retaining progress across movement and saves. Test that empty occupations grant no rank and a wiped formation stays dead.

## Formation balance and peace talks

Expose base attack and defense for each type. Start every nation at three troops per formation. Require Writing and a Military academy, then Steel and Engines to reach six, nine and twelve. Apply command limits to production, attacks, rally, cultural conversion and reinforcement. Award a general to a full twelve. Keep oversized legacy troops in reserve.

Track the first round of each war, warn about specific provocations and offer a route back to peace even when the nations lack Philosophy or have hit the opinion floor. Exercise negotiations through the actual campaign controls, a human opponent and AI simulations.

## Outcome

Empires 1.3.0 gives each unit a turn, adds worker projects and city territory, introduces staged formations and veterans, and records wars until the nations agree to peace. The versioned Windows package passed fresh extraction and native battle checks. Prior save slots and packages remain available.

[Feature](../features/empires.md) | [Validation](../validation/unit-turns.md)
