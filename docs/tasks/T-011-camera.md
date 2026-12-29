---
id: T-011
title: Right-drag camera controls
status: done
milestone: M1
type: fix
risk: low
schema: false
blueprint: [6,10]
labels: []
---

## Goal
Keep the camera still while the player points at units. Let the player grab the battlefield with the right mouse button regardless of which units are selected.

## Plan
Read the complete machine build guide 2026.11.2 and author policy at C:/Users/antho/Abner. No closer guide pin or instruction files. Follow decisions 0001–0008 and the existing nocode checkout. Use the offline Win32 C++17 client, MSVC, Direct3D 11, Direct2D, and native verification. Preserve uncommitted work, player data and running matches.

1. Trace right-click orders, formation drags and edge steering.
2. Turn edge steering off at startup. Reserve right-drag for panning and Ctrl + right-drag for line formations. Keep right clicks for orders and cancellation.
3. Update the controls, manual and blueprint. Verify the Windows client and simulation, then install and verify the tested executable.

## Acceptance
- [x] Pointer movement alone leaves the camera still by default. F2 enables edge steering.
- [x] Right-drag moves the view with no units, one unit or a group selected. Dragging preserves orders and active previews.
- [x] Clicks give orders and Ctrl + right-drag creates a line with a group.
- [x] The tested build is available locally with current controls and documentation.

## Outcome

The original client failed the new check for edge panning being off at startup. The installed **v0.3.0 + e87bb080** passed the native hardware client checks and simulation scenarios. Windows message checks covered quick drags, returning to the starting position, holding Ctrl at press, reversing at the western map edge and losing capture. The client also preserved building previews and group destinations during a pan. The checks use scripted mouse events. Camera feel still needs hands-on playtesting.

Updated the [field manual](../features/skirmish.md#camera-and-controls), [in-game controls](../frames/help.png) and [printable blueprint](../blueprint/v10.pdf).
