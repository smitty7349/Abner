---
id: T-035
title: Named battalions and standing orders
status: local candidate
milestone: M6
type: feature
risk: high
schema: true
blueprint: [3, 4, 8]
labels: []
---

## Goal

Keep a named force at its requested strength, direct its engagements, recover damaged members and reuse its orders in future battles.

## Scope

Offline battle controls, officer groups, production, local battalion plans, checkpoint extension and [battalion guide](../features/battalions.md).

## Acceptance

- Configure a mix including tanks, flak and engineers. Save it independently by profile and activate it by choice.
- Charge replacements through ordinary production, respecting a metal reserve, priority, power and training requirements. Send arrivals to the group.
- Choose engagement behavior and a patrol, withdraw damaged units to applicable repairs and rejoin after recovery.
- Check disabled, shortage, casualty, reload and invalid-data paths.

## Plan

Read the full shared guide 2026.11.2 and the November GitHub author policy for C:/Users/antho/Abner on nocode. No project guide pin or D:/ rules apply. Decisions 0001–0018 keep the Windows C++17, Direct3D and Sculta stack, native controls, local files and separate LAN Fronts. Work stays in this local candidate.

1. Extend officer groups and ordinary paid jobs. Keep active battalions in the simulation with explicit checkpoints and validation.
2. Add a battle panel in the native command UI. Keep named plans in an independent local file and activate only on request.
3. Add focused scenarios in tests/battalions.h, run isolated native checks and document results and controls.

## Questions

None.

## Outcome

Implemented [nine named battalion plans](../features/battalions.md) per local profile. A plan can recruit 24 regular unit types, including engineers, through normal idle production. Existing control groups keep their number. Ctrl+Shift+G opens the paused editor and preserves Ctrl+G for global type selection. Deployment and plan saving are separate choices. The highest active reserve protects battalion purchases. Existing manual jobs retain their place.

The simulation checks five engagement rules, route access, sight, nearby repairs, four patrol sectors and reinforcement priority. Checkpoint extension 17 stores active plans, rally positions and temporary maneuvers. A saved plan carries no free units across battles.

Focused MSVC C++17 scenarios passed under tmp/armies-035, including reserve, grid, priority, Tech Core, automatic opening, losses, live travel, patrol resumption, detours, fog, invalid data, profile isolation and battle frame reload. The isolated Windows client harness passed campaign and command checks. Reviewed battalions-small.bmp at 960 × 624, battalions.bmp at 1440 × 850 and the army group entry. With 1,195 metal, the test ordered a tank and engineer, retained 1,000 and sent the group on northern patrol. Review caught a legacy transport job that could join a new plan. It now stays in ordinary production.

Local feature evidence only. Combined candidate verification and packaging are tracked with the integration task. Human balance testing remains open.
