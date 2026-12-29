---
id: T-050
title: Plan the Empires military roster expansion
status: done
milestone: Empires military expansion
type: design
risk: low
schema: false
blueprint: [3, 4, 6, 8, 10]
labels: []
---

## Goal

Design a larger roster for the turn-based campaign. Give each addition a job, a reason to choose it over an existing unit and a way for another player to respond.

## Scope

Plan only. Document the proposal, its delivery order and its tests. The playable game, balance values, save format, executables and RTS remain unchanged.

## Plan

Read the full shared BUILD-GUIDE 2026.11.2 and the active GitHub author policy for C:/Users/antho/Abner on nocode. No D:/ scope or closer guide overrides. Follow ADR 0022 for the native offline C++17 campaign, local saves and separate Theater. Use the existing Markdown backlog. Check the Empires 1.7.0 rules, research, controls, production, tactical interface and campaign results. Specify the proposed roster and rollout, then check counts, dependencies, counters and local links.

## Acceptance

- Separate current units from additions and give every proposed type an unlock, production cost, battlefield job and counter.
- Include a first playable test, staged deliveries, AI and human controls, old-save protection and balance checks for all six victory paths.
- Keep implementation and release out of scope.

## Outcome

The [military roster plan](../empires-military-roster.md) proposes 32 additions to the eight types in [Empires 1.7](../features/empires.md). The five proposed updates end at 20 land, 12 naval and 8 air types. Only the planning task is complete. No campaign code or player data changed.
