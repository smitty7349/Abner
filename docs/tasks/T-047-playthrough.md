---
id: T-047
title: Empires campaign playthrough and usability
status: local candidate
milestone: Empires 1.5.0
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Play the current game, identify decisions and commands that need improving, implement changes and replay them. Protect existing campaigns.

## Plan

Read BUILD-GUIDE 2026.11.2 and the author policy at C:/Users/antho/Abner on nocode. No closer guide or D:/ scope. Follow ADR 0022 for native C++17, Direct2D and separate local Theater. Use isolated saves and the 1.4 native campaign for a baseline. Inspect real opening, movement, planning, AI encounters and end conditions. Use the existing atlas and panel design, change the client and campaign rules where play reveals friction, add regression checks, simulate campaigns and verify a local Windows package. Reserve a separate save format if state changes.

## Acceptance

Check the improvements through actual game commands. Preserve prior saves, fog, city recruitment and individual moves. Document results, limits and reproduction instructions in the player guide and verification record.

## Playtest findings and design

Seed 51703, Large, Tideborn, default Medium. Queue Terraces, Settler, Infantry and Ramparts. Automate the worker, explore with the scout and fortify the two capital guards. A paid infantry pair blocks production at 2/3 capacity. The queue says On hold. The city list does not show the problem. The turn review repeatedly asks for individual border guards and worker assists crowd out journal messages. The settler sees no city-spacing hint before moving. After founding Seaward and losing the last city to Verdant, the result reports a later Meridian Starfarer win and legacy points with no account of the player's elimination.

Keep the native panel geometry. Add city priorities, deployment requirements and advance warnings, group fortification in review, settlement details, readable journal, odds on incoming battles and a public race alert with a results recap. Persist the last-city event in a new save slot. Keep earlier archives. Exercise the opening, mixed orders, peaceful expansion, combat and loss through client inputs, rule checks and the packaged game.

## Outcome

Empires 1.5.0 adds actionable training alerts, a turn-review guard command, settler previews, hold odds, optional yielding of vacant fields, pact and victory warnings, paged reports, an elimination recap and same-map replay. A paid batch no longer consumes the next project's production turn when space opens. The new save slots preserve last-city events and read the previous versions. See the [playthrough record](../validation/playthrough.md).
