---
id: T-033
title: Rare Earths and Tech Core research
status: local candidate
milestone: M5
type: feature
risk: high
schema: true
blueprint: [3, 8]
labels: []
---

## Goal

Reward expansion and recovery with a match resource spent on optional electronics, orbital support and experimental weapons. Keep every existing price and prerequisite for ordinary armies.

## Plan

Checked the full shared guide 2026.11.2 and author amendment at %USERPROFILE%/Abner on nocode. No D:/ or closer overrides. Decisions 0001-0018 retain native MSVC C++17, Direct3D, Sculta, local saves and a separate LAN Fronts board.

1. Mark contested deposits on each map and pay Rare Earths for operating extractors and reclaiming enemy wreckage. Share the stockpile within a team.
2. Offer permanent match research at a Tech Core. Show the balance, sources and effects in the HUD. Require AI commanders to fund the same research.
3. Add format 15 checkpoint serialization, validation, round-trip and legacy tests. Verify economic rules, AI choices, upgrades, HUD, saved games and complete matches.
4. Document the changes, build a versioned local Windows candidate and verify its package, client checks and isolated recovery.

## Outcome

Windows x64 **v3.0.3 + 0745939d** adds [Rare Earths](../features/rare-earths.md). Sites use mirrored expansion seams from the existing map. Every 45 extractor-seconds yield one credit, with storage capped at 30. Enemy wrecks yield one or two on salvage. Research lasts for one battle. Allies share the effects and AI teammates leave spending to the human commander.

## Verification

- The scenario suite passed. At seed 314159, every tested map and Colossal layout had distinct, buildable expansion sites. Cases covered normal metal, shutdown, pooled income, capacity, salvage, one-time costs, tier checks, detection, jamming, orbital cooldowns, combat reload and shared teams.
- Checkpoints passed legacy, format 15, eight-side, partial income, purchased research, pickup and corrupt-data checks. Training and LAN Fronts remain separate.
- All 140 duel and 40 Frontier simulations passed. The roster check covered 35 armies in 15 matches. In a separate sample of 12 fixed-HQ Classic matches on Medium and Hard, 24 of 24 computer sides mined, 18 bought Sensors and 19 bought Orbital. None bought Weapons in that sample. Focused tests covered AI Weapons purchases and Skyfall firing.
- Audio, host and guest checksums at tick 12,000 and all four version tests passed. The Windows client passed on Direct3D hardware. Inspected the Core at 960 x 624 and the map at 1440 x 850. The full map hides the selected extractor or Core tier panel to keep deposits visible.
- The side-by-side ZIP passed package and checksum checks. The extracted executable and both documents matched their sources. The extracted game passed the client checks. An isolated update from v3.0.2 passed install, backup, recovery, interruption and rollback tests.
- Local candidate only. The running copy was left untouched. Long-term human balance and testing on a fresh machine remain open.
