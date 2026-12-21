---
id: T-016
title: Assisted openings and battlefield selection
status: done
milestone: M1
type: feature
risk: medium
schema: true
blueprint: [2,3,4,5,6,9,10]
labels: []
---

## Goal
Let players teach an opening while Auto is running, reuse more of their own early decisions and play on 20 additional distinct maps.

## Plan
Read the full shared guide 2026.11.2 and GitHub author policy at C:/Users/antho/Abner. No closer guide or instructions. Retain nocode, the current uncommitted work, Windows C++17, MSVC, native graphics, offline Sculta and decisions 0001-0009. Preserve the running client and saved profiles.

1. Separate player orders from Auto orders. Keep three local slots and migrate v1-v3 in src/profiles.h, src/profiles.cpp and tests/profiles.h.
2. Add quick setup, a preview and an assisted opening that respects live manual orders, existing layouts and ordinary resources.
3. Add ten duel and ten Frontier landscapes with native selection and distinct approaches.
4. Check gameplay, terrain access, native controls, installed build and guides.

## Acceptance
- [x] Players can teach setup alongside Auto without training on Auto's own decisions.
- [x] New openings reuse expansion choices, training, tiers, stance and outpost preferences. Players can inspect, disable or stop them.
- [x] Existing profiles, maps, rules, practice, orders, resource constraints and layout safety stay intact.
- [x] All 25 battlefields can be selected and played. Check both HQ types, navigation, resource access, objectives and player counts.

## Verification

Installed **v0.3.0 + 2a67c2db** locally and ran the Windows client checks on the installed executable. The native renderer passed 18 stress frames. The [browser](../frames/battlefields.png) and [small window](../frames/battlefields-small.png) checks covered hover, keyboard selection, cancellation, all 25 rows and deployment on all 20 new maps. [Copper Wells](../frames/new-duel.png) and [Starfall](../frames/new-frontier.png) show examples of the two map groups.

The scenarios covered migration of three older profile formats, [Quick setup](../frames/quick-setup.png), [player choices during Auto](../frames/assisted.png), manual priority, cancellation, power recovery and a saved layout with both HQ types on all 25 maps. Terrain checks compared coastlines and verified deposit placement, ports, routes, islands and outpost counts.

The original 90 duels and 10 Frontier games passed. The expanded suites passed 50 duels across all five duel modes and 30 Frontier games with two to four sides. Six Sculta asset packing tests passed. Human playtesting is still needed to judge map balance.
