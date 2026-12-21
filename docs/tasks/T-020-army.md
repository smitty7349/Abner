---
id: T-020
title: Army reports, transport, recovery and orbital salvage
status: done
milestone: M3
type: feature
risk: medium
schema: true
blueprint: [1,2,3,4,5,6,7,8,9,10,11]
labels: []
---

## Plan
Checked shared guide 2026.11.2 and active author policy at C:/Users/antho/Abner on nocode. Decisions 0001–0012 retain native Windows, local profiles, Sculta, no services. No D:/ mirror applies. Keep prior edits. Build and verify locally.

1. Measure production, losses, direct defeats, objective participation and airdrops by side. Add end-of-match and history comparisons with trends and suggestions. Keep all data on this PC.
2. Offer a fully paid loaded dropship and two terrain-specific engineer defenses. Add submarine support, a moving orbital objective and paid recovery of placed units or buildings. Rank the nearest five posts from the crew's starting positions, with an adjustable limit.
3. Migrate checkpoint format 3 to 4, preserving old sessions with missing analytics marked unavailable. Keep old career journals, profiles and templates readable. Exercise with pre-change and new data.
4. Verify native UI and simulation, game balance, packaging and player instructions.

## Acceptance
- [x] Records compare all opponents after the match and survive reload without revealing live data.
- [x] New orders respect existing terrain, costs, power, team and cancellation rules.
- [x] Submarines and orbit have useful roles, visible effects and understandable rewards.
- [x] Verify Windows build, transitions, save migration and archive contents.

## Outcome

Prepared **Abner v1.2.0 + 4f09b8a2** for local Windows x64 use. See the [field guide](../features/army.md), [decision 0013](../decisions/0013-army.md) and [blueprint v18](../blueprint/v18.pdf). New orders are also on the F1 screen. A match started before this version retains its timeline and skips the incomplete army comparison.

## Verification

- Gameplay scenarios passed, including two engineers sharing the five closest eligible sites out of 20. The test excludes friendly and reserved posts and checks for duplicates. Loaded orders, terrain checks, relocation, support, orbital interruption, history and profile tests passed.
- Three isolated legacy checkpoints imported from format 3, saved in format 4 and ran another 500 ticks each. Tests covered older journals, damaged records and resumed simulation.
- Standard bot runs passed 90 base and 50 expanded duels and 10 base and 30 expanded Frontier matches. Repeated eight Hard Career and Conquest matches across two to four sides after adding support submarines to eligible career fleets. All eight included submarines, up from one. Seven had orbital deliveries. The runs checked ledger consistency and resources. Human balance testing remains open.
- The MSVC build, audio tests, six Sculta packing tests and four version tests passed. The staged executable and the fresh ZIP extraction passed hardware Direct3D checks, including the new controls, local checkpoints and 18 stress frames each.
- Verified the three-file unsigned archive `out/Abner-v1.2.0-Windows-x64.zip` with SHA-256 `5186a361f95f3b35017a65e338bcbad2841bc8c94a687f418a01a28798a18b94`. Nothing was published.
