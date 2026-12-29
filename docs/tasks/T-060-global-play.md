---
id: T-060
title: Worldwide browser rooms and player accounts
status: doing
milestone: Online 0.2.0
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 4, 6, 8, 10]
labels: []
---

## Plan

Guide 2026.11.2 and the active author policy reviewed at C:/Users/antho/Abner on nocode. Preserve the MSVC, Canvas and LAN conventions in ADR 0024. Keep online hosting distinct from local play. The owner selected Corporate Synergy Solutions on Vercel and Convex, and requested email codes via Convex. Test compiling both authoritative C++ engines to WebAssembly for Convex in place of a persistent Windows bridge. Use pnpm for the new online package.

## Acceptance

Allow players to authenticate by email, invite players from other networks and return to saved, private results for both games. Keep game outcomes, player identity and seat authorization on the server. Verify deployed services and disclose any untested limits.

## Release extension

The owner requested a branded email, faster browser performance, real human opponents, and development and main branches. Rechecked guide 2026.11.2 in C:/Users/antho/Abner on feature/T-060-worlds. The two new branches start at the last published nocode revision. Preserve the existing MSVC and LAN builds. Send the feature through development review ahead of the main release. This is high risk because it introduces authentication, a schema and CI.

## Outcome

[Abner Worlds](https://abner-worlds.vercel.app) runs the original game logic on Convex and serves the browser bundle through Vercel. [Player and build instructions](../features/worlds.md), [ADR 0025](../decisions/0025-worlds.md) and [validation](../validation/worlds.md) describe the online preview separately from LAN hosting. Both production projects are in Corporate Synergy Solutions. The web package uses its own version number.
