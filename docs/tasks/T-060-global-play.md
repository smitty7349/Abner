---
id: T-060
title: Worldwide browser rooms and player accounts
status: doing
milestone: Online 0.3.0
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 4, 6, 8, 10]
labels: [security-review]
---

## Plan

Guide 2026.11.2 and the active author policy reviewed at C:/Users/antho/Abner on nocode. Preserve the MSVC, Canvas and LAN conventions in ADR 0024. Keep online hosting distinct from local play. The owner selected Corporate Synergy Solutions on Vercel and Convex, and requested email codes via Convex. Test compiling both authoritative C++ engines to WebAssembly for Convex in place of a persistent Windows bridge. Use pnpm for the new online package.

After the final context reset, rechecked guide 2026.11.2 and the author policy at C:/Users/antho/Abner on feature/T-060-worlds. Retain ADR 0024 and 0025, MSVC and LAN support, and the pnpm package and installed Convex guidance under online. Verify same-session token refresh and upgrading a running battle with regression tests.

## Acceptance

Allow players to authenticate by email, invite players from other networks and return to saved, private results for both games. Keep game outcomes, player identity and seat authorization on the server. Verify deployed services and disclose any untested limits.

## Release extension

The owner requested a branded email, faster browser performance, real human opponents, and development and main branches. Rechecked guide 2026.11.2 in C:/Users/antho/Abner on feature/T-060-worlds. The two new branches start at the last published nocode revision. Preserve the existing MSVC and LAN builds. Send the feature through development review ahead of the main release. This is high risk because it introduces authentication, a schema and CI.

## Multiplayer settings and career

Rechecked guide 2026.11.2 after context reset at C:/Users/antho/Abner. Keep separate MSVC, LAN and hosted builds under ADR 0024 and 0025. Add optional practice with a clean reset on guest arrival, common match rules, private XP and opt-in career bonuses. Exercise both engines, expiration, reconnects, stale actions and progression before the development release.

## Questions

Should the corrected branch go to development for CI and human review? The third review reported a same-session refresh during sign-out. The author reproduced it and fixed it. The three-round limit leaves the changes after c117095 without another council verdict. Owner approval and passing checks are still required for integration and release.

## Outcome

[Abner Worlds](https://abner-worlds.vercel.app) runs the original game logic on Convex and serves the browser bundle through Vercel. [Player and build instructions](../features/worlds.md), [ADR 0025](../decisions/0025-worlds.md) and [validation](../validation/worlds.md) describe the online preview separately from LAN hosting. Both production projects are in Corporate Synergy Solutions. The web package uses its own version number.

First review of ebfd820 requested changes from all three providers. Sol scored 8/10, Opus 7/10 and Gemini 8/10. Fixed expiry and guest selection, transient authentication recovery, reconnects, action queues, interpolation, fog and mobile detail. The parallel quality, correctness and security checks also informed fixes for guest departure, sign-out, bounded cleanup and release source validation. Repeated the two-browser invitation tests for custom settings and practice reset in both games. See the validation notes for test scope.

Second review of 0cafcc9 scored 8/10 across all three providers. The sign-out retry now keeps the session available until the service confirms revocation. A replacement battle runner catches up while the current one keeps publishing. Practice results return to the lobby. Controls are bound to their match, eliminated guests cannot end campaigns, and per-seat order limits use an exact index. AI bounty multipliers now apply to every human and the palette shows pace-adjusted base times. Background tabs retain the longer grace period because mobile app switches also trigger visibility changes.

Third review of c117095 had two approvals at 9/10 from Opus and Gemini. Sol requested changes at 8/10. Sol's remaining S3 case involved a second tab refreshing a Convex token during sign-out. Compare the Better Auth session token alone so a failed request preserves the session for retry and a confirmed sign-out clears it and notifies other tabs. Opus also noted a deployment risk for battles started on the prior release. Handle a journal without a tail as a one-time handoff. Both sign-out tests and the legacy handoff test failed before the fixes and passed afterward. All 25 room and sign-out checks passed. No fourth review was run. The review tools did not report token usage.
