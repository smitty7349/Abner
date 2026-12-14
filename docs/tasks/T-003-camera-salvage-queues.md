---
id: T-003
title: Expand coastal skirmishes, improve controls and weight beacon capture
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [1,2,3,4,5,6,8,9,10]
labels: []
---

## Goal
Make it easy to pan from the starting shore and zoom out to the whole battlefield. Pay metal for clearing trees and rocks. Let the player order several units at once and put multiple production buildings to work.

## Scope
Windows game camera, input, interface, simulation, native tests and field manual. Preserve the user's running match and the existing rules for active units, power and the unique flagship.

## Acceptance
- [x] Wheel zoom from the starting corner keeps the playfield in frame. A full overview shows all four corners and returns to play easily.
- [x] Dragging, edge scrolling, keyboard controls, minimap, resizing and focus changes respect camera bounds and existing orders.
- [x] Both players can claim one-time metal from ordinary trees and rocks. Camera position and rendering cannot affect rewards.
- [x] A batch can be queued at one producer or shared across matching producers. Multiple producers can run together when affordable.
- [x] Windows client checks cover the supplied screenshot dimensions. Field manual and build match the controls.
- [x] All three AI levels are available with both match speeds and HQ types.
- [x] The broader playtest pass covers guidance, construction, group orders, visual feedback and performance.
- [x] Choose different, larger maps with playable routes, meaningful terrain choices and a minimum ten minutes of play.
- [x] Base and mobile shields protect nearby allies, show charge and coverage, recharge after a delay and obey power rules.
- [x] Ground, sea and air units have explicit target categories and visible role information. Unsupported orders leave existing orders intact.
- [x] Beacon control reflects both numbers and unit types. Equal strength freezes a contest. Both sides can see the totals.

## Plan
Read the complete shared guide 2026.11.2 and amended author policy, working root %USERPROFILE%/Abner. Hash matches the active November policy. No project guide pin or task generator. ADR 0001 governs this offline desktop checkout on unborn nocode. ADRs 0002 and 0003 preserve the roster and power rules. No PR or release work.
1. Reproduce the intermediate zoom bug with a client check before changing the viewport math. Build to a separate path while Abner is running.
2. Update View, App and HUD navigation. Exercise wheel anchors, panning, the minimap and the full map in the native client.
3. Put resource clearing in the simulation and share the layout with the renderer. Add one-time payout checks. Use the existing production rules for batch and parallel orders.
4. Run native scenarios, the full Windows build and hidden graphics checks. Inspect the captured frames and update the field manual.

5. Added during the playtest at the player's request. Add Easy, Medium and Hard to deployment as a separate choice from Classic and Blitz. Keep both openings equal and test actual AI behavior across levels and presets.
6. The player requested an hour of further improvements starting at 22:19 Pacific. Use the same build to refine guidance, input, group behavior and visual feedback. Profile realistic problems in simulation and graphics and verify improvements without disrupting the running game.
7. Add two distinct larger maps, shared land and water terrain rules, a visible explanation while playing, and a ten-minute minimum on both presets. Verify the maps' connections, openings, timing and AI. Guide 2026.11.2 and author policy rechecked after context reset in the same working root, same overrides.
8. Include both kinds of shields requested during play. Keep them optional, rule-bound and available to both sides. Preserve the artist's original Blender file.
9. Make repair options visible and let the engineer escort and repair a friendly mobile unit. Add a target table shared by game rules, command validation and the HUD with tests across all domains.
10. Rechecked the full guide 2026.11.2 and author policy on the second context reset. Same %USERPROFILE%/Abner root and native stack, no change to overrides. Profile the long routes and distant view, then test the final rules across the full match matrix.
11. Add player-requested weighted capture and use the same strength table in the game, AI, HUD and manual. Test a mixed capture, a deadlock, an ownership reversal and both price and score outcomes.

## Questions
The player reported difficult pan and zoom and supplied a paused, off-center view. Reward amounts and camera tuning are initial playtest choices.
The player also requested three AI difficulty levels. Medium preserves the current decision pace.

## Outcome
Checked locally on 2026-12-13. The Windows game (local `out/Abner.exe`) includes all three maps, AI levels and both match presets. The [field manual](../features/skirmish.md), [decision record](../decisions/0004-skirmish-control.md) and [blueprint](../blueprint/v5.pdf) describe the new rules. The existing session continued running on its old version. The new executable passed a separate hidden launch from its final path. Its SHA-256 is B6B6D0154D169B93B9759F447E5CAB04862A9E0C0682FFFA802CD01B3E832BCB.

- The initial zoom check reproduced the offset from the starting shore at 2000 by 1169. Inspected the corrected [shore view](../frames/shore-zoom.png), [full map](../frames/map.png) and [Frost Divide](../frames/divide.png). The native test also checked 1024 by 640 and 1920 by 1080, wheel anchoring, minimap, edge toggle, keyboard, dragging, orbit bounds and the return view.
- Tested [harvesting](../frames/harvest.png), [parallel production](../frames/parallel.png), [engineer construction](../frames/build-menu.png), cancellations and resumption. The exact-bank scenario uses a clear fixture so passive income stays isolated from movement rewards. The scripted client tour disables the opponent for the deterministic offshore capture. The full matches exercise active opponents.
- Tested [shield coverage](../frames/shield.png), [repairs](../frames/repair.png), [mixed target eligibility](../frames/roles.png), [beacon pressure](../frames/capture.png), [a capture alert](../frames/secured.png) and both help pages for [unit roles](../frames/guide-roles.png) and [field rules](../frames/guide-field.png). Checked neutralization, deadlock, reversal, score and the capture rate ceiling.
- Repeated all 36 complete AI matches. Classic lasted 602.20 to 1176.95 game seconds. All 18 Blitz results came from the score at 600 seconds. Three independent 20 Hz Blitz matches using the new weights completed after ten wall-clock minutes on Riven Sound, Twin Narrows and Frost Divide. The last tick of Blitz remains protected even if a hit coincides with 10:00.
- A 128-unit Frost Divide movement probe exposed repeated route generation above the 50 ms tick budget. Nearby slots now share connected long routes and the regression checks reuse. The simulation also ran 240 ticks starting with 300 trained units. The Direct3D hardware client rendered 18 full-map frames with 320 added units and read back the final frame. The strategic view reuses terrain for at most 0.6 seconds. All contacts and scores refresh independently. These short checks do not establish sustained frame rates.
- Blender 5.3.1 exported 40 mesh groups. Removing the two new mesh records from the binary reproduces the original 38-record hash. The original Blender project, the opening terrain samples and all 4,338 placed objects match the earlier version after accounting for the two inserted mesh IDs. The new shield designs are in a separate library (local `art/Shields.blend`).

The final matrix also counted occupants at every beacon each tick and checked the reported strength, ownership, income and score eligibility. All 36 results matched the previous run. A copy of the executable passed the hidden client suite in an isolated working directory with only an empty folder for test output. The game loaded its bundled models and shaders there.

Local unsigned prototype. Human balance testing, independent review and integration are pending. No branch changes or external publication.
