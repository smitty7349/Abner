---
id: T-001
title: Play Riven Sound on Windows
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [1,2,3,4,5,6,7,8,9,10]
labels: []
---

## Goal
Play a complete local match against a computer and edit its original models in Blender.

## Scope
One offline Windows game with deployment, battle, pause, field help and a result. The design source is the player's updated roster, 12-building brief, land and sea variants, 16 supplied images and the desktop blueprint. No browser routes, external design, online service or release.

## Acceptance
- [x] A standalone x64 launch and a usable first move.
- [x] Editable Blender library and validated export for both sides.
- [x] Economy, construction, three domains, simple technology, queues, formation orders and ferry routing.
- [x] Contested control, HQ outcome, computer opposition and clean restart.
- [x] Verify high unit count, render output and input handlers with scripted player controls.

## Plan
Checked full machine guide 2026.11.2 (SHA256 matches the November amendment) and GitHub author policy. Working root %USERPROFILE%/Abner. No project guide copy or pre-existing overrides. The explicit task uses Windows and Blender. See ADR 0001 for desktop exceptions. Empty checkout, no remote heads or task scripts. No publication or branch changes.
1. Review product, roles, asset handoff and memory model. Export v1, then revise to v2 for the new roster and scoring.
2. Author original models in art/ and a separate export step in tools/. Reopen and validate names and triangles.
3. Build the local simulation and AI under src/. Add native scenario tests under tests/.
4. Add Direct3D world, HUD, controls, feedback and Windows build. Inspect the recorded frames and run a smoke match.
5. Follow the added art brief in the same checkout. Implement the optional fixed HQ, Leviathan and coastal variants. Stage a second Blender scene from the Windows snapshot. Check the paired sheets and true scale comparison. Revise the blueprint to v3.
6. Update play and rebuild documentation, record limits and evidence.

## Questions
The player chose the playable Windows skirmish with editable Blender models. Later instructions replace the original roster and timer. See ADR 0002.

## Outcome
The standalone game (local `out/Abner.exe`) and editable source (local `art/Riven.blend`) were built and checked locally. The shared guide 2026.11.2 was rechecked at %USERPROFILE%/Abner after context recovery. The desktop exceptions remain as recorded in [ADR 0001](../decisions/0001-stack.md).

- A full rebuild from the saved file exported 38 model groups and 50,772 triangles. The export matched the pre-staging mesh bundle byte for byte. The Windows x64 executable contains the mesh bundle and shader source. The library opens with 16 packed references. Scene 02 has two forces of 20 objects, 5 beacons, 10 free deposits, terrain, scenery, four cameras and two lights.
- The native scenarios passed for scoring, contesting, HQ loss, repeat production, living tech requirements, grid overlap, water variants, the unique flagship, ferries, long routes and the fixed HQ. The high population test added 300 mobile units and completed 240 simulation ticks. Idle player and AI versus AI runs reached outcomes in Classic and Blitz.
- The hidden client exercised the hardware Direct3D path, menu choices, player input handlers, factory queue, offshore placement, formation orders, island objective view, pause, help, results and restart. Checked three buffer sizes from 1024 × 640 to 1920 × 1080. The stress draw added 320 units. These scripted checks do not measure sustained performance or replace human balance testing.
- Inspected [deployment area](../frames/play.png), [Command Mech](../frames/mech.png), [fixed HQ](../frames/anchor.png), [assembly](../frames/assembly.png), [offshore rig](../frames/rig.png) and [strategic zoom](../frames/map.png).
- Inspected [mobile studies](../../art/Field-guide.png), [structures](../../art/Structures.png), [common scale](../../art/Scale.png) and [the opening Blender view](../../art/Home-shore.png). Updated the [field manual](../features/skirmish.md), [art direction](../art-direction.md) and [blueprint](../blueprint/v3.pdf).

Local prototype only. Unpublished and unsigned. No remote, branch changes, PR, external review, CI or deployment. The task remains in doing pending independent review or integration. Art is stylized, the staging scene is a snapshot, terrain props are decorative and match balance still needs human playtesting.
