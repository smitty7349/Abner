---
id: T-057
title: Uncharted campaigns and first contact
status: local candidate
milestone: Empires 1.18.0
type: feature
risk: high
schema: true
blueprint: [2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Give each nation a hidden starting position. Keep map settings and the excitement of finding new neighbors through exploration.

## Plan

Checked the full shared guide 2026.11.2 and active author policy at C:/Users/antho/Abner on nocode, including a recheck following the context reset. No D:/ scope or closer overrides. ADR 0022 governs the separate native Windows C++17 game. Trace setup, sight, diplomacy and standings. Generate balanced starts, store mutual encounters, guard information against indirect disclosures, verify saved campaigns and check the portable Windows pair.

## Acceptance

- World size, geography, format, local players and difficulty remain selectable. The map and spawn sites are private until launch.
- Each capital has usable territory. Exploration reveals other nations. Sight loss never revokes contact or grants permanent live sight.
- Diplomacy, rival decisions, alerts and reports respect contact. Preserve shared vision for allies and privacy during handoffs.
- Legacy campaigns keep original geography and diplomatic access. Validate the native package, imports and automatic campaign runs.

## Outcome

[Empires 1.18.0](../features/empires.md#playing-the-world) assigns hidden starting positions when the player confirms a new campaign. Diplomacy and live comparisons open on first contact. Local Windows packaging and [validation](../validation/empires-contact.md) passed. Previous builds and original save files remain in place.
