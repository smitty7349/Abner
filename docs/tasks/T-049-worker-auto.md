---
id: T-049
title: Empires city upgrades, combined arms and victory balance
status: local candidate
milestone: Empires 1.7.0
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Use remaining worker actions to improve every reachable owned field and coastal water tile. Let cities invest in district protection, train better soldiers, launch patrol boats and fly sorties. Make the race legible and keep all six paths available across all four nations.

## Plan

Read the full shared BUILD-GUIDE 2026.11.2 and active GitHub author policy in C:/Users/antho/Abner. Preserve nocode conventions and ADR 0022 for offline C++17 on Windows, native campaign slots and separate Theater. No D drive overrides. Extend the existing worker, production, climate and victory rules. Check empires/storage.cpp with isolated v8 slots and v1 through v7 imports. Integrate worker_coverage_test.inl, disaster_test.inl and storage8_test.inl, check the native controls and verify an extracted local 1.7.0 package beside 1.6.0.

The expanded work includes ten building lines, the graduate and tier tests, naval and ranged orders, air missions and their native checks. Compare technology in standings.inl and explain the goals in campaign_results.inl. Model nation and opening terrain preferences in world.cpp and send rival expeditions to charted seats in rival.cpp. Validate the rules and simulate all map sizes with fully automated diplomacy. Keep this candidate local.

## Acceptance

Workers use legal land routes, including journeys of several turns, assist other enabled cities and build fisheries from shore. Preserve manual orders, holds, costs and previews. Provide district protection for existing and new disasters without shielding neighbors. Compare all seats without leaking hidden positions. Count original capitals for Dominion and require cities, working Banks and savings for Prosperity. Explain each target and ensure every nation can earn every ending on every size. Compare campaign outcomes without forcing a winner. Verify long-range targeting, ship and aircraft controls, district automation and save imports in isolation.

## Outcome

Empires 1.7.0 adds district upgrades and protection, national worker automation, academy graduates, naval and air operations, ranged fire and public race standings. The [verification record](../validation/worker-auto.md) covers campaign balance, native controls, migration and the local build.
