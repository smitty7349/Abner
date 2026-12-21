---
id: T-027
title: Choose transport passengers before production
status: local candidate
milestone: M4
type: feature
risk: medium
schema: true
blueprint: [1, 2, 3, 6, 9, 10]
labels: []
---

## Goal

Choose a mix of land vehicles for a landing carrier or dropship and have them aboard at launch.

## Plan

Read the complete shared guide 2026.11.2 and GitHub author amendment at C:/Users/antho/Abner on nocode. Decisions 0001 through 0015 retain local Markdown tasks, native Windows MSVC, Sculta, Direct3D and offline persistence. Decision 0013 requires combined orders to pay for all passengers and saved batches to preserve the mix. No D:/ override applies.

1. Extend production and checkpoint storage to carry the passenger list with each order, including partially occupied transports.
2. Support mouse and keyboard selection, saved choices, repeat, sharing and batch dispatch.
3. Verify the simulation, compatibility with earlier saves, launch and unloading in the Windows client and portable packaging.

## Outcome

Local v2.2.1 + a7294835 adds a [passenger picker](../features/army.md#choose-passengers) at naval yards and airfields. Set up to eight or four seats respectively. Orders retain the exact mix through queue sharing, repeat, group dispatch and save recovery. Template format 4 separates each remembered quick order from its saved batch. Checkpoint format 9 stores custom orders. Older flights keep the original four passengers.

## Verification

- The simulation suite passed, including restrictions, combined costs, power and tech interruptions, cancellation, loss, dispatch, legacy saves and malformed passenger lists.
- The Windows client and the extracted portable build both passed the Direct3D suite. A six-passenger carrier and a three-passenger dropship launched, appeared in Idle and landed all nine vehicles at C after right-click orders. Reviewed both pickers and cards at 960 by 624.
- Local Fronts host and guest agreed at tick 12000 with checksum 2710919887. All four version tests and six Sculta tests passed. The portable ZIP, SHA-256 and all three extracted files matched the local build.
