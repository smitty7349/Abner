---
id: T-004
title: Guided matches, Frontier maps, unit orders and Sculta models
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [2,3,4,5,6,8,9,10]
labels: []
---

## Goal
Give a unit or group a sequence of jobs. Show what is left, what finished and who is free. Make attack and defense choices visible. Allow new game art to be authored in Sculta.

## Plan
Read and rechecked the full guide 2026.11.2 and amended author policy after context reset at %USERPROFILE%/Abner. Hash matches the active policy. No closer guide pin. ADRs 0001–0004 govern the native C++17 MSVC and Direct3D offline build on unborn nocode, the model library, HQ opening, power and skirmish rules. The player requested Sculta as an alternative authoring tool. Keep the existing library editable and the game self-contained. No PR, deployment or machine configuration changes.

1. Test mixed orders, cancellation, patrols, idle eligibility and stance effects in the simulation.
2. Add persistent queue input, a visible sequence, completion alert and idle picker, with group stance controls.
3. Use Sculta for a pilot 3D deposit and verify the packaged model alongside the unchanged roster.
4. Verify simulation, full matches and Windows input and rendering. Update controls, decisions and local build.
5. The player added onboarding during implementation. Add an optional guided practice map using actual construction, orders, stances and capture. Preserve the deployment selections on return.
6. Add Capture the Flag, King of the Hill and HQ Siege. Follow the player's expansion request with two distinct Frontier landscapes, abandoned bases and one to three rival AIs.
7. After the second reset, rechecked the full machine guide 2026.11.2 and author policy at %USERPROFILE%/Abner. The same native Windows and offline overrides apply. Publish the complete buildable game and Sculta sources to the empty public smitty7349/Abner nocode branch as requested. Keep original Blender files and reference images local.
8. Make the camera pan toward the pointer across broad side and corner zones. Leave room to pick units, hold the view with Ctrl and toggle mouse panning with F2.
9. Add an estimated win percentage for a visible enemy under the pointer and suggest a reinforcement. Leave selection and orders under player control. Check multiple Tech Cores and document backup behavior.

## Acceptance
- [x] Five mixed orders execute sequentially. Interruptions do not report success.
- [x] Idle units can be selected individually and completed groups recalled.
- [x] Attack and Defense are mutually exclusive and reversible.
- [x] Sculta content loads from the game executable with no running editor.
- [x] The guide works for both HQ types. The chosen AI and match rules resume on fresh deployment.
- [x] Frontier supports two to four independent sides, five abandoned sites and a full 20-minute clock.
- [x] Mouse movement pans toward a side or corner. Clicking an overview unit zooms to it.
- [x] Visible contacts show an estimate and suggested reinforcement. Hidden units cannot change the estimate.

## Outcome

See the [field manual](../features/skirmish.md), [model workflow](../features/sculta.md), [decision](../decisions/0005-frontier-and-sculta.md) and [blueprint](../blueprint/v6.pdf).

- Native scenarios exercised order replacement, stance changes, backup Tech Cores, targeting, visible support, repair and power. Six asset tests checked replacement and preservation of unmodified records.
- The five duel modes completed 90 simulated games across all three original maps, three AI levels and two HQ types. A Frost Divide duel initially crossed the 30-minute test limit. The AI now redistributes excess guards after the opening. The rerun finished that match in 1,361.7 seconds.
- Six Frontier simulations reached 24,000 ticks apiece. Fixtures check draw and victory codes, separate visibility, all deposits, late HQ recovery, construction near ruins and a blocked wetland turn.
- The Direct3D Windows client completed guided practice on all five maps with both starts. It checked [mouse movement](../frames/mouse-pan.png), [group orders](../frames/orders.png), [idle selection](../frames/idle.png), [visible reinforcements](../frames/forecast.png), full-map bounds and rematches.
- The initial publication includes exported geometry, generated art studies, source, docs and tests. Original reference libraries and packaged executables stay local. Human balance tests and calibration of the battle preview remain open.
