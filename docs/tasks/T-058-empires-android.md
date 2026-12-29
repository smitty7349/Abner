---
id: T-058
title: Android campaign and field command
status: local preview
milestone: Empires 1.19.0
type: feature
risk: high
schema: false
blueprint: [1, 2, 3, 4, 6, 8, 10]
labels: []
---

## Goal

Make a local Android build of Empires playable by touch, with an installable preview and a path to Play internal testing.

## Plan

Read the full shared guide 2026.11.2 and active author policy in C:/Users/antho/Abner on nocode, rechecked after context reset. No D:/ scope or closer overrides. Preserve ADR 0022 and the native Windows builds. Use an isolated SDK, NDK, Java and emulator toolchain after owner acceptance, share the gameplay code and verify the Android artifacts separately.

## Acceptance

- Pan, zoom, select, queue, give orders, meet AI rivals, end turns and resume the local campaign.
- Offer real-time field command and automatic resolution for defended land engagements. Allow a practice drill without modifying campaign data.
- Verify the installable APK and the unsigned Play bundle. No distribution, account creation or release credentials in the project.

## Outcome

See the [Android guide](../../empires/android/README.md) and [local validation](../validation/empires-android.md).
