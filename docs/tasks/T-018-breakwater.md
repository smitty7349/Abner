---
id: T-018
title: Breakwater single-player release
status: done
milestone: M2
type: feature
risk: medium
schema: true
blueprint: [1,2,3,4,6,7,8,9,10,11]
labels: []
---

## Goal
Make Abner rewarding to play across multiple sessions, improve the moment-to-moment presentation and prepare a portable offline Windows release for players.

## Plan
Read the full guide 2026.11.2 and GitHub author policy in C:/Users/antho/Abner. No closer guide or agent instructions. Follow the existing nocode project, decisions 0001–0010, Windows x64, C++17, Direct3D, offline Sculta and local data conventions. Preserve the running game, existing edits and private references. No new hosted services.

1. Add a six-operation campaign, optional goals, objective events and local records. Keep skirmish, practice and settings independent.
2. Integrate campaign and player options into deployment and gameplay. Improve visual feedback, motion and offline sound.
3. Verify game scenarios, old modes, campaign scoring and saves, UI at multiple sizes and native Windows performance. Review regressions and document evidence.
4. Package the verified game with a quick guide, version notes and checksum. Verify an extracted build. Keep publication and signing separate.

## Acceptance
- [x] Play, retry and progress through the new operations with visible goals and saved results.
- [x] Preserve existing modes and local profiles. Players can control presentation.
- [x] Check animation, audio, controls, native client, gameplay and release contents.
- [x] Produce a portable release without personal files or a developer tool requirement.

## Outcome

Prepared **Abner Breakwater v1.0.0 + 4528d9af** for local distribution on Windows x64. The initial portable single-player milestone advances the major version. Ordinary changed builds resume at v1.0.1. The prior v0.3.1 process stayed open during installation. See the [campaign guide](../features/breakwater.md), [quick start](../PLAY.txt), [release notes](../RELEASE.txt) and [printable blueprint](../blueprint/v16.pdf).

The new title leads to guided practice, a six-operation campaign or the original skirmish setup. Reviewed screens using the native back buffer. Corrected a cache timer that covered the HQ panel, clipped mission text, a skirmish HQ choice leaking into the campaign and a delay in the star reveal. Added a confirmation before leaving a live match and guarded unreadable and stale progress files.

## Verification

- Native MSVC x64 build with the Sculta model pack and no compiler warnings. The scripted client checked all six briefings, retries, records, profile isolation, fullscreen and reduced motion. Reviewed the title, briefing, cache, pause, settings, fleet and result views. Hardware client checks also passed from the extracted ZIP, including 18 stress frames. Isolated rendering checks covered the software fallback.
- Gameplay scenarios passed including actual cache ticks, carryover, ties, bonus objectives, star retention, save parsing, profiles, AI and match rules. All 90 base duels, 50 expanded duels, 10 base Frontier and 30 expanded Frontier simulations passed. All six campaign bot matches ended normally. Medium three-player Frontier now contests the open corner. Wins by start in the expanded sample were 4, 5 and 1. Human balance testing remains open.
- Audio checks rendered the 161.6-second original score cycle and tested the 13 cues, separate controls and silence. No listening test on the player's speakers. Four version tests and six Sculta pack tests passed.
- Checked clean extraction and two normal starts using a temporary data folder. The second start read the first session's setting. A separate local file test checked progress restoration, a stale writer and a newer unreadable version. Existing player files were excluded from the tests.
- Created and independently checked the three-file archive `out/Abner-v1.0.0-Windows-x64.zip`. SHA-256 `dd10573fc75bbcf7568d8c8e8869591defbfc7506ab04c6bb7ed25d7ca04cc1a`. The separate 20-second preview uses staged in-engine scenes and the original music. The build is unsigned. Public hosting and signing remain owner decisions.
