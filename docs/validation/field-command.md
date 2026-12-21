# Field Command | Windows 3.0.0 candidate

**Local build v3.0.0 + fe35966b** was verified on December 20, 2026. It is a playable unsigned Windows x64 candidate. Public distribution, signing, external hardware certification and human onboarding trials remain open.

- The portable archive is `Abner-v3.0.0-Windows-x64.zip`. Its SHA-256 is `88e903b5399c466c07f9a96ded359a9a553d9dccc2a4e847cf00de2f3cee0bd6`.
- Close all previous copies before play. Back up %LOCALAPPDATA%\Abner or follow the [backup and restore guide](../features/recovery.md). Versions share player data. Keep the old data with 2.3.0 for rollback.
- See [Play](../PLAY.txt) for controls, [Release](../RELEASE.txt) for changes and the [roadmap](../ROADMAP.md) for acceptance targets.

## Player checks

| Area | What passed locally |
| --- | --- |
| Economy | [Extractor tests](../../tests/autosites.h) cover sites beyond 60 units, underwater deposits, zero upfront metal, reservations and a hidden rival taking a site. A 50-site request on a smaller map queued the available sites. Native checks exercise the Build all buttons, Auto build's Enter and normal construction's single-site Enter. |
| Crew | [Five engineers](../../tests/crew.h) queued 32 jobs each and finished all 160 deposits on Starfall with enemy fire removed. From zero starting metal the first complete 20-second sample was at 13 minutes. With seven hostile stationary HQs and no AI orders, a separate run lost three engineers and finished 107 sites. Repeat All with survivors for unclaimed deposits. Paid unfinished projects use Resume or Help. |
| Army | Mixed route preview, blocked ships, clearing mines, replacement lift after a lost carrier, and a direct order near the edge of the screen. Use [Ctrl+L](../features/routes.md) for lift and [Ctrl+F](../features/directives.md) for AI orders and reserves. |
| Campaign | Thirteen operations, 44 Academy exercises, convoy, environmental effects, allied projects and [challenge code](../features/challenges.md) checks. The timeline uses samples. Challenge codes share starting conditions only. |
| Career | [Tours](../features/career.md#continuing-past-level-50) and legacy XP migration, skills, promotions, medals, profile isolation and history. Also loaded an existing pre-3.0 career in memory, deployed and round-tripped it without rewriting the source record. Prior resets yield the guaranteed XP for reaching 50. Discarded surplus and erased choices cannot be reconstructed. |
| Recovery | Three manual slots, three rotating saves, unreadable newest copy, previous checkpoint formats, order persistence through reload including all 160 extractor reservations, failed writes and recovery. Playback of old versions is not guaranteed. |
| Other | Profiles, key remapping, contrast, diagnostics, 161.6 seconds of rendered audio and five factions over 15 roster matches. Private Fronts host and guest agreed on tick 12,000 with checksum 2620482441 on loopback. Full 3D battles remain offline. |

## Build and update

Preserved the 2.3.0 source and portable package. The clean export reproduced its input label +75496ebb. A fresh 3.0 source export built with MSVC, Sculta and build.cmd also reproduced the label and packed assets. This establishes matching inputs. Executables may carry different linker metadata.

The ZIP passed the package checker. Independently extracted files matched the executable, PLAY.txt and RELEASE.txt byte for byte. The extracted game passed the hidden hardware Direct3D client suite. The [setup exercise](../../tools/test_setup.ps1) used a temporary per-user folder for install, 2.3.0 to 3.0.0 update, backup, restore, rollback, interruption, invalid checksum and damaged package checks. It left the active installation in place.

## Rendered performance

The packaged executable ran on an Intel Core i9-14900HX with 32 logical processors, 32 GB of RAM and NVIDIA GeForce RTX 4070 Laptop graphics. The [workload](../features/benchmark.md) starts with 800 troops at 4v4 Verdant Delta under ordinary sight and includes effects, HUD, scripted panning and a GPU completion wait on every frame. Another game was open and a CPU simulation was running. These short hidden-window samples do not measure physical input, displayed latency, heat soak or a minimum PC.

| Preset | Pixels | Span | Mean FPS | Median ms | p95 ms | p99 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Balanced | 1280x720 | 48 | 84.0 | 10.9 | 16.4 | 31.2 |
| Balanced | 1280x720 | 160 | 73.6 | 12.7 | 19.5 | 31.1 |
| Balanced | 1280x720 | 560 | 75.5 | 12.0 | 30.0 | 31.2 |
| Balanced | 1920x1080 | 48 | 34.0 | 30.8 | 31.8 | 32.6 |
| Balanced | 1920x1080 | 160 | 31.5 | 31.0 | 44.5 | 48.6 |
| Balanced | 1920x1080 | 560 | 31.6 | 31.0 | 45.2 | 46.5 |
| Performance | 1280x720 | 48 | 103.3 | 8.6 | 15.5 | 18.3 |
| Performance | 1280x720 | 160 | 85.5 | 10.4 | 17.3 | 30.5 |
| Performance | 1280x720 | 560 | 98.3 | 9.1 | 15.7 | 30.8 |
| Performance | 1920x1080 | 48 | 38.0 | 30.3 | 32.0 | 34.0 |
| Performance | 1920x1080 | 160 | 32.0 | 30.8 | 32.9 | 46.7 |
| Performance | 1920x1080 | 560 | 32.6 | 30.7 | 31.6 | 32.3 |

The camera moved every sampled frame with zero elapsed-time clamps. 1080p averages exceeded 30 FPS but fell short of 60, with occasional slower frames. See the raw [Balanced](benchmark-balanced.txt) and [Performance](benchmark-performance.txt) results. Additional devices, sustained play and a visible user session are still needed before recommending hardware.

## Match outcomes and limitations

The earlier standard and expanded runs passed 90 and 50 simulations, with 10 and 30 Frontier simulations. The [108-match Colossal sweep](endurance.md) completed 72 simulated hours on a development snapshot. These runs predate the final player controls and other changes. The matrix is useful for finding risks. It cannot certify the packaged version.

### Candidate spot checks

Five [targeted full matches](candidate-matches.csv) used the candidate simulation in a separate headless executable. These ran one match at a time while other development and validation work continued. The first two revisit the worst p99 and maximum from the development matrix. The last three compare lineup formats with convoys enabled on the same terrain and seed.

| Trial | Battlefield | Format | Peak troops | p99 ms | Worst ms | Ticks over 50 ms |
| ---: | --- | --- | ---: | ---: | ---: | ---: |
| 35 | Starfall | 8 solo | 408 | 28.94 | 74.84 | 34 |
| 26 | Compass Lake | 8 solo | 414 | 20.51 | 69.50 | 1 |
| 73 | Verdant Delta | 4v4 | 599 | 16.90 | 46.93 | 0 |
| 85 | Verdant Delta | 4 pairs | 497 | 16.94 | 34.24 | 0 |
| 97 | Verdant Delta | 8 solo | 429 | 16.09 | 27.56 | 0 |

All five checked 48,000 ticks, economy bounds, score reconciliation and winner. Four finished under the 25 ms p99 target. Starfall still exceeded it at 28.94 ms. The Verdant Delta 4v4 match fielded an experimental. The two smaller-team formats did not. These observations need a broader repeat before any claim of balanced starts or consistently smooth play.

### Why revisit eight-solo starts

In the development matrix, outer seats won all 36 eight-solo games. For a closer look, the candidate simulation sampled each side every two minutes in [three solo openings](solo-openings.csv). Run `build.cmd endurance`, then `build\endurance.exe 35 --opening`. Repeat with 26 and 97. These sample Starfall, Compass Lake and Verdant Delta. Each row below averages 12 side observations across those three matches. Units count the current roster. Posts count held objectives. Points use the whole completed seconds of control credited to each side.

| Minutes | Starts | Extractors | Reactors | Units | Posts | Points |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 2 | Outer | 5.0 | 3.0 | 7.8 | 1.7 | 80.8 |
| 2 | Inner | 5.0 | 2.9 | 7.4 | 1.2 | 84.8 |
| 4 | Outer | 13.2 | 7.8 | 18.0 | 2.5 | 348.8 |
| 4 | Inner | 13.9 | 6.8 | 15.4 | 1.2 | 186.0 |
| 8 | Outer | 14.0 | 14.8 | 51.2 | 2.4 | 828.5 |
| 8 | Inner | 13.7 | 13.3 | 40.7 | 1.8 | 536.4 |
| 12 | Outer | 13.8 | 16.9 | 57.2 | 2.2 | 1309.9 |
| 12 | Inner | 13.4 | 13.4 | 38.3 | 1.5 | 804.5 |

Inner starts are close to their first outpost. The gap opens between minutes two and four despite similar extractor counts. At four minutes the inner group holds about half as many posts and has fewer reactors and units. At 12 minutes it averages more kills but still trails in total control. This is consistent with concentrated fighting between neighboring starts. It does not establish cause. Test swapped seats with the same commander, income and weather before changing spawn locations or unit costs. The smaller treasuries also warrant a separate test of experimental production.

## Before wider distribution

- Repeat the complete matrix on a frozen executable. Investigate inner-seat and experimental production differences, late stalls and frame-time spikes.
- Confirm asset distribution rights, sign the release and verify installation, updates and failure recovery on another Windows machine without developer tools. No signing certificate was available in the current user's store.
- Measure a visible session on additional hardware and run Fronts between separate machines. Test ten new players on first capture, ferrying, ally support and understanding a loss. Record voluntary rematches. Automated input cannot establish whether these tasks are easy to learn.
