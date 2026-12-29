---
id: T-046
title: Terrain, exploration and city reinforcements
status: local candidate
milestone: Empires 1.4.0
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Make a unit's position matter on every land type. Explain the benefit before a move and show what the player gains by staying there.

## Plan

Checked BUILD-GUIDE 2026.11.2 and the author policy in C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. Keep ADR 0022's native Windows campaign, local saves, Direct2D atlas and separate Theater. Derive bonuses from the actual occupants. Check tactical odds, city income, fog, AI play and the packaged campaign.

## Acceptance

Honor ownership for economic benefits. Let military units use natural cover on neutral land. Do not stack flat bonuses per troop, reveal unseen enemies, duplicate city yields or keep bonuses after departure. Keep saved games, existing terrain counters, worker improvements and both campaign battle options working. Verify with generated worlds, campaign tests and an extracted Windows package.

## Expanded scope

Offer a persistent automatic exploration order for a troop type or a mixed army. Seek unseen country, respect movement and fog, avoid combat, and leave title unchanged. Let the player cancel or switch to fortification. Retain the old save slots and import 1.3 campaigns. Keep new recruitment in cities, even during defense, for both humans and AI. Rally and Gather must use actual troops.

## Outcome

The 1.4.0 campaign gives troops a saved Explore order, remembers observed border hazards and reports terrain effects. Troops can switch to Fortify without adding soldiers. City training, Muster and emergency city militia provide new soldiers. Both players and rivals reinforce field positions from the map. See [the local verification record](../validation/terrain.md).
