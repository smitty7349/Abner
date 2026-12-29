---
id: T-015
title: Queue construction while saving metal
status: done
milestone: M1
type: feature
risk: medium
schema: false
blueprint: [3,4,6,9,10]
labels: []
---

## Goal
Accept a valid build order when the player lacks metal so they can manage other units while the economy catches up. Let players upgrade all buildings of a type, restore health when a tier changes and dispatch engineers to damaged structures.

## Plan
Checked the full shared guide 2026.11.2 and GitHub author policy at C:/Users/antho/Abner. No closer guide or instructions. Follow decisions 0001–0009, especially 0006 on unpaid footprints. Keep the nocode checkout, existing edits, native Windows C++17, MSVC, Direct3D 11, Direct2D and offline Sculta. Preserve player profiles and the live match.

1. Trace manual placement, upgrades, production and existing saved-layout queues.
2. Reuse the unpaid order path for manual sites. Show the shortfall and let the player cancel before payment.
3. Let upgrades and the Tech Core construction project wait for metal. Add a one-click option to advance matching buildings by one tier each. Keep satellite placement immediate.
4. Test placement, selection changes, reservations, payment and cancellation. Verify the installed client and guides.

## Acceptance
- [x] A valid site can wait for metal, including a local reactor at a fixed HQ. Illegal sites still fail.
- [x] Unpaid work holds no metal. Once eligible it charges exactly once and proceeds after deselection.
- [x] Upgrades and the long Tech Core project retain their prerequisites. Pending orders can be canceled.
- [x] Upgrade all shows quantity and total cost. It skips ineligible buildings and lets the player cancel outstanding orders of that type.
- [x] Each completed upgrade restores the upgraded entity to full HP. Waiting and cancellation give no healing. Preserve paid production progress and current shield charge.
- [x] Engineers repair damaged friendly buildings on land and at sea. Unfinished structures retain their existing resume behavior.
- [x] Simulation and Windows client checks cover the new behavior and existing games.

## Verification

Installed **v0.3.0 + f5d71a35** locally. The installed Windows client passed the Direct3D hardware checks, including 18 stress frames. A [factory waiting for 20 more metal](../frames/pending-build.png) started after switching selection to the HQ. The [three-reactor order](../frames/upgrade-all.png) upgraded the selected reactor and left [two cancellable upgrades](../frames/upgrade-wait.png). Right-click repair and the [Repair button](../frames/structure-repair.png) assigned two engineers to the same damaged factory.

Scenario tests covered fixed HQ training while waiting for metal, occupied sites, lost prerequisites, mixed tiers, full health on payment, repairs on land and at sea, interruption and depot service. All 90 simulated duels, 10 Frontier matches and six Sculta packing checks passed. The scenarios exercise the new player orders directly. The automated matches check existing gameplay. Repair balance still needs human playtesting.
