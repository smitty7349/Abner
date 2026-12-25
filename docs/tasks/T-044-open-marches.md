---
id: T-044
title: Open marches, linked roads and city queues
status: local candidate
milestone: Empires 1.2
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Let a player commit the last soldier to a march and take the risk of exposing towns and territory. Connect roads on the map and make the connected routes count when moving units.

## Plan

Checked BUILD-GUIDE 2026.11.2 and GitHub author policy in C:/Users/antho/Abner on nocode. ADR 0022 applies. Preserve the separate native C++17 Windows campaign, Direct2D atlas, 3D theater, local saves and side-by-side packaging. No D:/ scope.

Update world rules and tests for full departures, empty opposition, routes and road building. Update rival choices, map art, orders and help. Verify continuity with existing saves, rule tests, rival simulations, the native UI and the extracted package.

## Field control

The player clarified that moving troops onto neutral ground must leave it neutral. Distinguish the nation controlling a field army from legal ownership in the atlas, combat, AI and saves. Offer explicit purchase and cultural expansion alongside wartime conquest. Show treaty and opinion consequences in Relations and the battle council.

## Army and city orders

Reproduce the 23-infantry garrison with six single guards, including a tile shared with a worker. Select the destination and box the sources. Show how many soldiers arrive and how many tiles become unguarded. Keep Rally as a separate order for leaving guards.

Give each city a persistent five-slot queue including current work. Accept any legal mixture of buildings and training, including repeated troops. Switching panels must preserve progress. Advance on completion, including Rush. Protect manual orders from governor replacement and preserve the list through holds and saved turns.

## Acceptance

Move the only soldier, the whole mixed army or a chosen part. Retain workers and ownership until a rival occupies exposed land. No phantom defense or free movement through hostile territory. Roads link to neighboring roads and cities, improve travel along the route and respect fog. Verify the controls, previous saves and the original game's isolation.

## Outcome

Empires 1.2.0 adds Gather, unguarded territory, connected roads, camps, explicit land acquisition and a five-slot production queue shared by buildings and training in each city. The new save slots preserve earlier campaigns. Verified the local candidate with campaign tests, 432 AI simulations and the extracted Windows package. Conquest remained rare on Vast maps.

[Feature](../features/empires.md) | [Validation](../validation/open-marches.md)
