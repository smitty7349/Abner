---
id: T-028
title: Combat rewards, salvage and battle economy
status: local candidate
milestone: M4
type: feature
risk: high
schema: true
blueprint: [1, 2, 3, 6, 9, 10]
labels: []
---

## Goal

Pay for destroying enemy units, reward veterans and upgrades, and make the outcome visible in progression and postmatch reports. Keep the value destroyed separate from metal earned.

## Plan

Read shared guide 2026.11.2 and the GitHub author amendment at C:/Users/antho/Abner on nocode. Project decisions 0001 through 0015 keep native MSVC, Sculta, Direct3D, offline local profiles, Markdown tasks and separate Fronts rules. No D:/ override applies.

1. Credit the attacking side once for each eligible unit destroyed. Apply higher payouts to veteran and upgraded units and scale player rewards with difficulty. Attribute direct fire, defenses, mines, explosions, strikes and fallout. Preserve salvage and rebuilding as separate choices.
2. Track match metal, target value, combat XP and milestones. Persist counters, extend medals, and add an economy view to the postmatch army report. Support older checkpoint and career files.
3. Exercise rewards, attribution, economy balance, profile and checkpoint round trips, and native UI flows. Verify a local Windows build and portable ZIP.

## Outcome

Local v2.2.2 + 56945536 adds [combat bounties and recovery bonuses](../features/army.md#battlefield-economy). Hover over a known enemy for a preview, or over METAL to review earnings. Results and History show separate bounty, salvage and destroyed-value columns in the Army report under E. Combat adds up to 1,000 XP per completed battle. Flagship Hunter, Veteran Hunter and Salvage Tycoon each unlock a title and award 500 XP once per profile.

[Decision 0016](../decisions/0016-combat-rewards.md) records the solo rules and compatibility choices. Career format 7 and checkpoint format 10 retain new progress. Existing histories without economy data do not show an empty economy report. Resumed legacy battles mark partial records.

## Verification

- The full simulation suite passed, including promotion and upgrade scaling, the combat XP cap, friendly fire, repeated hits, chain explosions, overlapping fallout, transport losses and salvage. The maximum combined payout for every unit type stayed below the original price. A combat notice for lost passengers uses the wreck position after movement.
- Career and checkpoint tests passed for old records, partial histories, corrupt data, fallout attribution, persistent titles and prestige. The native client passed the Direct3D checks. Reviewed target previews, payouts, medal details and two- and four-player economy reports.
- Local Fronts host and guest agreed at tick 12,000 with checksum 2710919887. All four version tests and six Sculta pack tests passed.
- The portable ZIP passed its checksum and package checks. The three extracted files matched the local build byte for byte, and the extracted executable passed the Direct3D suite. No public release or push.
