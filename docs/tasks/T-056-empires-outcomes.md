---
id: T-056
title: Campaign outcomes and naval and air miniatures
status: local candidate
milestone: Empires 1.17.0
type: feature
risk: high
schema: true
blueprint: [2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Let research, industry and military training improve a nation's chances without awarding a win for discovery, building counts or accumulated resources.

## Plan

Read the full BUILD-GUIDE 2026.11.2 and active author policy at C:/Users/antho/Abner on nocode. No D:/ scope or closer override. ADR 0022 governs the separate native Windows C++17 game. Trace every way to win, define visible outcomes, preserve previous saves, update rivals and player explanations, and check the rules, generated worlds, campaign runs and both packaged Windows executables. Rechecked guide 2026.11.2 and author policy after context reset at the same root. Extend the native miniature renderer to the full air and sea roster.

## Acceptance

- Discovery never wins an active game. Tech comparisons stay visible. Military infrastructure improves troop production and combat capability.
- Five paths measure capital control, sustained local prosperity, peaceful expansion, diplomatic cooperation and settlement of a colony. No score win at the deadline.
- Victory alerts, standings and the result screen use those rules. Old saves remain readable. New progress survives save and reload.
- Exercise both positive and negative cases for every path and test end-to-end campaigns and the local package.
- Check 12 naval designs and eight airframes across fleet orders, the map and the command panels.

## Outcome

[Empires 1.17.0](../features/empires.md#victory-race) drops Discovery and the score tiebreaker from live campaigns. A carrier's visible load, flight previews and detailed ship and aircraft illustrations now use the same renderer as the land forces. The Windows candidate passed [local validation](../validation/empires-outcomes.md). Previous packages and saves remain in place.
