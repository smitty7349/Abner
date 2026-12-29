---
id: T-025
title: Clear the battlefield for group orders
status: local candidate
milestone: M4
type: feature
risk: medium
schema: false
blueprint: [1, 2, 3, 4, 6, 9, 10]
labels: []
---

## Goal

Let a player select a mobile group and use the entire field for movement without fighting four sides of menus.

## Scope and acceptance

- Clear the panels automatically for groups. Keep movement, combat feedback and formation placement readable. Make the full controls easy to recover by mouse and keyboard.
- Test the actual pointer destinations over former HUD regions, including the minimap. Preserve the camera, selection and orders across the switch.
- Keep production, targeting, construction and lessons usable. Leave match rules and saved data intact.

## Plan

Checked the full shared guide 2026.11.2 and GitHub author amendment at C:/Users/antho/Abner on nocode. Decisions 0001 through 0015 govern native MSVC, Sculta, Direct3D, local Markdown tasks, Windows packaging and offline saves. No project guide mirror or D:/ override applies.

1. Inspect the group selection, overlay drawing and mouse handling paths in the current Windows client.
2. Use the existing game colors and keyboard conventions. Keep the projection stable and give revealed terrain normal input.
3. Exercise compact and expanded controls in the native graphics checks, review captures and verify the Windows package.

## Outcome

Selecting or recalling a group of deployed mobile units clears all four HUD edges. The [group strip](../frames/group-field.png) disappears during drags. Right-clicks and Ctrl formations work over the strip itself and over the former minimap. End or Commands restores the normal panels, including filters and detailed forecasts, without moving the camera. Building groups, placement, Practice and Academy keep their controls.

Review identified a double-click hazard when the first click restored a panel over a unit. The second click follows the original unit. The selection tests also caught a filter being closed mid-task by Ctrl+G. Explicitly expanded filters now stay open during that action.

Verified local unsigned **v2.1.2 + af893d19** with the native Direct3D checks, including 960×624 and 1440×850 group navigation, keyboard access, fresh selection, stage transitions and the original formation, HUD and filter checks. Reviewed a six-unit field capture. Simulation scenarios, version tests and Sculta tests passed. Fronts peers agreed on checksum 2710919887 at tick 12000. The Windows package passed checksum and contents checks. The extracted executable matches the tested build. A separate reward check compared ten-minute wins and losses across the ten operations and all four difficulty settings. No reward rules changed.

Existing sessions stay on their running build until relaunched. Mouse feel still needs hands-on playtesting.
