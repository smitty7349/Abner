---
id: T-055
title: Veteran ranks, city sieges and War mode
status: local candidate
milestone: Empires 1.16.0
type: feature
risk: high
schema: true
blueprint: [2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Reward experienced formations beyond three wins and give cities with walls time to respond to an invasion. Let a player mobilize all cities for land training in one action.

## Plan

Checked the full BUILD-GUIDE 2026.11.2 and the author policy at C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. ADR 0022 governs offline Windows C++17 Empires. Reuse the existing upgrade path, test human and rival orders, preserve old saves in separate slots and verify a new portable build in isolation.

## Acceptance

- Surviving formations advance to ten through contested victories with automatic bonuses and three milestone rewards. Existing choices and unspent training stay usable.
- Walls, Bastion and Citadel each buy additional response time. Multiple attackers cannot skip the owner's turn. A protected, empty city also holds.
- The city inspector, battle council and incoming warning explain what happens next. Computer opponents can siege cities and reinforce their own.
- C and F6 control national War mode. Local threats, training time, unit strength, food and deployment room guide production. Normal queues, jobs and military progress survive switching modes.
- New and old saves load. No previous build or save is overwritten.

## Outcome

[Empires 1.16.0](../features/empires.md#war-mode-and-city-walls) adds F6 mobilization, upgradeable walls and ranks through ten. The portable Windows build passed [local validation](../validation/empires-sieges.md). The original game files and prior save slots stay in place.
