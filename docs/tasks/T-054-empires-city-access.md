---
id: T-054
title: City production requirements and borrowed services
status: local candidate
milestone: Empires 1.15.0
type: feature
risk: high
schema: false
blueprint: [2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Help players quickly identify what they can build, why an upgrade is unavailable and what a linked city contributes.

## Scope

Cover production, land training, shipyards, airfields, space projects, domestic and foreign links, the relic inspector and home-territory combat. Keep the v11 save layout and existing orders.

## Plan

Checked the complete BUILD-GUIDE 2026.11.2 and author policy at C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. ADR 0022 governs offline C++17 Empires. Preserve the original RTS and existing builds. Trace the rules through the city panels, governors and rivals. Run the headless suite, load prior saves, test the interface and verify the extracted Windows package.

## Acceptance

- Buildings have a filtered view and a full view with explicit reasons. The mouse and keyboard use the same rules.
- Population, research, local tiers and site constraints apply to new projects. Route loss cannot strand an existing queue.
- Connected cities give limited, visible benefits without cloning buildings, technology or victory progress.
- Relic inspection explains the ongoing culture yield and how to obtain it.
- Both armies see the same home-territory rule in previews and battle results. Training explains the rank limit.

## Outcome

[Empires 1.15.0](../features/empires.md#city-production-and-trade-support) explains locked projects and lets connected cities support each other. The inspector shows relic culture, the battle council shows home pride and the training panel explains the third rank. The Windows package passed [local validation](../validation/empires-city-access.md).
