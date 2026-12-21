---
id: T-021
title: Keep XP clear of the match summary
status: done
milestone: M3
type: fix
risk: low
schema: false
blueprint: [6,7,10]
labels: []
---

## Goal
Players can read the result, points and promotion together and open either report after a match.

## Plan
Checked the full shared guide 2026.11.2 and author policy at C:/Users/antho/Abner. The existing nocode branch follows decisions 0001–0013, native MSVC, Direct3D and Sculta. No closer instructions or D:/ copies apply. Preserve the current game session, local changes and profile data.

1. Exercise the real reward path on a wide four-player results screen and reproduce the overlap before the fix.
2. Reserve header space for XP and the army action. Check narrow windows, different outpost counts and existing report navigation.
3. Verify the native patch and the extracted local Windows package.

## Outcome

The fixed corner card covered scores when the report extended into its margin. The results panel now positions the XP and Army controls together. A wide Frontier screen reserves a column above the chart when the side margin is too small. Other layouts place the controls beside the results. Scoring, progression and saved data are unchanged.

## Verification

- The client regression failed at 1903 × 1009 on the prior layout after the real end-of-match reward path ran. It now passes. The checks cover 5, 10 and 20 posts, a four-player loss, a promotion, resizing to 1920 × 800 and 960 × 624, opening both reports and returning to the result.
- Checked the rendered summaries and the standard victory screen. The native scenarios, Direct3D client and a second client run from the extracted Windows ZIP passed.
- Local unsigned build **v1.2.1 + 66814152**. Verified archive SHA-256 `134884c33d82f90b84bf4880e810ab162b072fed9fcd84ebe42556d6e607f2b3`. The active v1.1.0 process stayed open. Nothing was published.
