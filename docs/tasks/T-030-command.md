---
id: T-030
title: Abner 3.0 field command and Windows release candidate
status: local candidate
milestone: M5
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
labels: []
---

## Goal

Deliver the playable local 3.0 Windows milestone from the [release plan](../ROADMAP.md). Protect the current source, player saves, offline play and LAN Fronts.

## Scope and acceptance

- Clean export and rebuild, source snapshot without private project files, versioned rollback package.
- Army route and transport support, AI directives and strategies, dynamic terrain and convoy gameplay.
- Linked operations and tactical exercises, repeatable seeds, career and results, polish and accessibility.
- Recoverable checkpoints, release tools and performance evidence. Record outside playtest, signing and distribution requirements separately.

## Plan

Read the complete canonical build guide 2026.11.2 and author amendment at %USERPROFILE%/Abner on nocode. Decisions 0001-0018 retain native C++17 MSVC, Win32 Direct3D, Sculta sources, separate Fronts, local data, working checkout and local delivery. No D:/ overrides or web deployment apply.

1. Verify portable 2.3.0 and snapshot game, tests, art and documents. Build a clean export.
2. Update game, orders, AI, campaigns, terrain, renderer, HUD and controls. Exercise simulation, saves and native client flows.
3. Extend checkpoint compatibility, recovery, diagnostics and packaging. Verify a clean Windows build, native play, offline AI matches, Fronts and extracted archive.
4. Update player instructions and release evidence. Keep unverified external criteria explicit.

## Result

Windows x64 3.0.0 + fe35966b is packaged as a local candidate. The continuing career, map-wide extractor sweep, crew assignment and large-order save checks are included. See the [verification report](../validation/field-command.md) for local evidence, simulation limits and the public release criteria still open.
