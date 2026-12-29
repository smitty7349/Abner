---
id: T-052
title: Gold, oases and desert development
status: local candidate
milestone: Empires 1.13.0
type: feature
risk: high
schema: true
blueprint: [3, 4, 6, 8, 10]
labels: []
---

## Goal

Make settling dunes a choice between food, credits, mining and production.

## Scope

Add gold and oases to generated dunes. Give workers trading posts and solar farms. Include artwork, inspection, automated workers and rivals, compatible saves and the player guide.

## Plan

Read the full BUILD-GUIDE 2026.11.2 and author policy at C:/Users/antho/Abner on nocode. No D:/ scope or closer overrides. ADR 0022 governs offline C++17 Empires and the separate Theater. Preserve 1.12 builds and old saves. Verify a new local Windows package.

## Acceptance

- Dune resources are discoverable on seeded worlds and pay the correct district or nation.
- Workers can build and connect each project, including by Auto. Research gates and old road behavior hold.
- Save import, reload, campaign, interface and package checks pass.

## Outcome

Empires 1.13.0 adds [desert development](../features/empires.md#desert-development), a desert start finder and worker and rival support. Existing maps retain their resources and support both new projects. The Windows x64 package passed [local validation](../validation/desert-development.md).
