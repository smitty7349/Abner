# Empires on Android

Accepted for the local 1.19.0 preview on 2026-12-27. Extends [the desktop decision](0022-empires.md).

## Decision

Keep the strategic rules, AI, sight and file format in C++17. Android runs them through the NDK on a serialized worker with an 8 MiB stack. Java receives snapshots for the active player and submits validated commands. Android Canvas draws the map. An isolated in-memory Sortie uses the same encounter, combat director and scoring as Theater. OpenGL ES 2 renders its terrain and the packed roster. Leaving a field early discards it. Only a completed encounter changes the campaign, after rechecking the assault.

## Consequences

The Windows launcher, Direct3D renderer and file locations remain independent. Android uses one private campaign slot with an atomic file replacement. Losing the process during a live battle returns to the last committed campaign order. No network, login, storage permissions, synchronization or cloud transfer are required. An Android app bundle and a separately identified development APK come from the same Gradle project. Testing a preview must never require the Play upload key. A future Play release still needs an agreed permanent application ID, signing, device testing and the developer account owner.
