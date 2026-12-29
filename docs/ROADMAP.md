# Abner 3.0 through 4.0 | Release plan

**Sister game** | [Empires 1.0.0](features/empires.md) runs independently. Test city management and hotseat handoffs with players, and compare economic openings against military, scientific and diplomatic paths. [Local validation](validation/empires.md).

**Current local candidate** | [3.7.0 Private teams](features/private-duels.md) adds mixed human and AI lineups, up to four commanders and one invited spectator. [Test record](validation/private-teams.md). Next, test simultaneous play and reconnects across separate Windows PCs, including long matches, packet loss and latency. Public matchmaking, protected internet traffic and host migration remain future work.

## Historical proposal

The original proposal below describes the v2.3.0 baseline. See the [Field Command candidate report](validation/field-command.md) for 3.0 implementation, test results and remaining gates.

**Baseline** | Windows x64 v2.3.0 + 75496ebb, December 20, 2026. This is a proposal. Only the items under the current build and its test record are available today.

## Two reasons to change the major number

**3.0** should make a forty-minute battle worth finishing, worth saving and easy to share as a challenge. A player can give a coordinated order on the strategic map, see why some units need help getting there, take over an ally's flank and recover a losing position. A new player can install, learn, save and update without the development machine.

**4.0** should let another person take the allied seat in that same 3D battle. A group can start privately, fill empty seats with AI, reconnect after a dropped connection and finish with the same result. The offline campaign stays playable independently.

A patch fixes or tunes existing play. A minor version introduces one playable milestone. A major version earns its number through a new experience and a tested transition for players. See [versioning](features/versioning.md). These numbers are checkpoints, not automatic dates.

## What is working now

- [Colossal Frontier](features/skirmish.md#colossal-frontier) offers twelve large variants of existing battlefields. Up to eight HQs can play as rivals or allies. The human and the AI share control, resources, vision and points on a team.
- [Experimental factories](features/army.md#experimental-factory) create a late choice between siege and an armored advance. Each experimental takes a slot and sustained power. The ordinary factory types add flagship slots independently.
- The offline game already has [ten campaign operations](features/operations.md), [42 Academy exercises](features/academy.md), [commander progression](features/career.md), [world conquest](features/legacy.md), automation and army reports. A new player already has many systems to learn.
- [Fronts](features/link.md) supports a separate ten-minute tactical board on trusted private networks. It shares visibility of armies and has its own order set. A host leaving ends the room. It cannot reconnect a participant mid-match. Its loopback check proves local agreement on that mode only.
- A Windows executable, portable ZIP, checksum, player guide and release notes are built locally. The ZIP is unsigned. The current working tree contains important source and test files missing from the last commit. A checkout of that commit cannot reproduce this build.

### A measured 4 vs 4 match

I ran a complete 40-minute Colossal match on Verdant Delta, seed 4123, with eight Medium AI commanders, fixed HQs and normal game rules. This test ran the simulation as fast as possible on the development PC without rendering, human input or networking. The formation and combat behavior came from the AI.

- The match finished all 48,000 simulation ticks in 192.6 seconds. Live trained units across both teams peaked at **601** around minute twelve. The separate 800-unit rendering test uses a prepared layout with full visibility.
- The median tick took **3.43 ms**, the 99th percentile took **9.64 ms**, and the slowest tick took **40.70 ms**. None exceeded the 50 ms simulation budget. Camera input, rendering cost, screen resolution and sustained frame rate still need measurement in real play.
- The final lead change came around **07:14**. The winning team led by about 458 points at ten minutes and finished ahead by about 15,519. One run cannot establish map balance. Repeat with reversed starts, different maps and human players. Record when the trailing team can no longer catch up even with a clean sweep, separately from the last lead change.

## Before adding another system

1. Preserve the working version. Review the changed and untracked files, identify game inputs, exclude original reference art, personal profiles and build products, and make a recoverable source snapshot. Rebuild on a clean Windows machine. Check that the input fingerprint, packed art and shipped version agree.
2. Keep a repeatable late-game test. Sample full matches, camera response, frame times, memory, stalled orders, blocked factory exits, passenger waits and AI spending. Report the seed, lineup, difficulty, build and hardware. Separate timing of the simulation from rendering and loading.
3. Watch five first-time players without coaching. Ask them to start a match, capture an island, call help, counter an experimental and explain the final score. Record the first decision they cannot make. Fix recurring failures before adding buttons.

## From 2.3 to 3.0

| Candidate | Player-visible deliverable | Test before advancing |
| --- | --- | --- |
| 2.3.x | Reliable installation and recovery. Keyboard and mouse orders work around every screen edge. | A clean build, package, launch, save, upgrade and restore on a second PC. Test windowed, ultrawide and high-DPI layouts. |
| 2.4 | A selected army previews its route. Show who can go directly, who needs transport and who cannot reach the destination. One click requests the missing lift. | Move a mixed force through a narrow crossing and onto an island. Destroy the first carrier. Every passenger arrives, waits for a replacement or gets a specific explanation. |
| 2.5 | Give an ally a job such as hold, escort, raid or reinforce. Set a spending reserve. Show what it accepted, the ETA and why it declined an order. | The ally protects a reserved project, relinquishes directly ordered units and reports a lost objective. Save and resume halfway through. |
| 2.6 | Give each front a purpose. Pilot a contested supply route and AI responses to spotted siege weapons. | Losing one post opens another decision. Measure whether one start, one early capture or one superweapon predicts nearly every win. |
| 2.7 | A connected three-operation team campaign teaches the new systems. Include a short optional drill for both experimentals and an after-action timeline with jump points. | A new player can explain why they lost, locate the turning point and try a different plan on the same seed. |
| 3.0 candidate | A tested public Windows build, a clear first-run path, multiple recoverable saves, versioned challenge seeds and a way to report problems. | Meet the release checks below on the actual package. Preserve a prior working installer or ZIP and a compatible backup of player data. |

### A first scenario to build

In **The Broken Crossing**, one player guards a narrow coast while an ally prepares a sea lift. At minute eight, both teams see a convoy route. Escorting the convoy delivers temporary field repairs for the next push. Raiding it denies that benefit. Ignoring it leaves the attack force free to take another outpost. The reward expires so it cannot compound for the rest of the match.

A storm then cuts reconnaissance over the central island. A defender can pull back, hunt a spotter or use a Bastion to cover the landing. The attacker can spend power on Skyfall or send two transport groups around the flank. Show convoy ETA, route and threatened beaches directly on the terrain. Reuse existing resources and keep this rule optional until players demonstrate several viable responses.

### Proposed 3.0 release checks

- **Responsiveness.** Name minimum and recommended Windows PCs before advertising performance. Target 30 FPS minimum and 60 FPS recommended at 1080p, measured during busy combat including effects, UI and camera movement. Publish frame-time distributions. At 20 simulation ticks per second the budget is 50 ms. Aim for a 99th-percentile simulation tick under 25 ms at normal speed and no sustained backlog. Test 4 vs 4, four pairs and eight solo with real fog, orders and path changes.
- **Scale and balance.** Run all twelve Colossal maps in those three formats, each with at least three seeds. That is 108 full matches before difficulty and seat swaps. Compare spawn advantage, transport use, military spending, first meaningful contact, lost leads, comeback frequency and time spent after a result is mathematically certain. Investigate outliers. Keep a smaller regression set for every build.
- **Player understanding.** Aim for eight of ten new testers to complete a first capture, ferry a squad, request help and explain a loss without coaching. Ask who voluntarily starts a second match and what plan they want to try. Five early observations guide design. A larger test checks whether fixes helped.
- **Recovery.** Add rotating autosaves and manual slots alongside the current single checkpoint per profile. Try a failed write, corrupt newest save, interrupted update and restore from the previous backup. Keep old career ranks, campaign stars, templates and preferences. State which in-progress saves and replays carry over.
- **Distribution.** Choose one Windows release channel. Confirm the included assets may ship, sign the candidate, test installing without developer tools and verify a rollback. Offer a portable build, release notes and opt-in diagnostics containing the build, settings and last orders without personal files. Resolve every known crash, save-loss bug and match blocker before widening distribution.

## From 3.0 to 4.0

| Candidate | First playable result | What must hold |
| --- | --- | --- |
| 3.1 | Record a full offline match as timed orders, with a versioned starting state and periodic checkpoints. | Replaying the same battle gives matching scores, production, visibility and final state. Find the first differing tick on failure. |
| 3.2 | Two PCs run one normal 3D match together on a private network, one human per HQ. | Both players see the proper fog, queues and objectives. Pause, speed, AI, command ownership and shared spending follow explicit rules. |
| 3.3 | Leave a game, let an AI defend and reclaim the same army after reconnecting. | Simulate delayed orders, a disconnect during loading and an interrupted siege. There are no double purchases, duplicated troops or lost scores. |
| 3.4 | Private internet co-op and duels by invitation. | Test across households. Authenticate seats, protect traffic, validate orders and share only permitted information. Agree on who hosts and pays for relays or servers. |
| 3.5 | Private 2 vs 2, then 4 vs 4. Teammates may lend a group or explicitly opt into shared control. | Fill empty seats with AI, stop griefing through spending and permissions, test reconnects and agree on the match result across eight PCs. |
| 4.0 candidate | Invite friends into a full-scale 3D battle with spectators, replay and recovery. | Pass repeated 40-minute matches under varied latency and packet loss. Publish support scope, outage behavior and compatibility policy. Verify offline play without a service. |

Prototype synchronizing orders early. The current Fronts test is a useful reference. Compare results on different CPUs before relying on identical simulation on every device. For public competitive play, prefer a server that owns the match, validates orders and limits what opponents can see. Measure bandwidth and hosting cost per completed match before promising free persistent service.

Friends-only play can ship without a public ladder. Ranked play adds matchmaking, seasons, fair teams, verified results, abuse handling, support and enough concurrent players to find a reasonable opponent. Keep career stat bonuses out of competitive results. Test co-op first. If online operation is out of scope, an alternative 4.0 is a persistent offline campaign with branching front lines, a scenario editor and shareable challenges.

## Decisions and costs

These are planning estimates for one experienced full-time game developer with periodic art, QA and outside playtesting. They assume Windows only and reuse of the current engine. They exclude console ports, a hosted competitive ladder and full art replacement.

- Allow **one to two weeks** for a reproducible baseline, performance measurements and the first usability sessions. Re-estimate after that work.
- Budget **four to eight months** for a polished offline 3.0 including playtest iterations. Cut extra campaign content before cutting responsiveness, save recovery or onboarding.
- Budget **another nine to eighteen months** for full online 4.0. The first two-PC experiment will show how much simulation work is reusable. A networking specialist can reduce that risk. Ongoing hosting, support and incident response continue after launch.

The biggest schedule risks are late-game pathfinding, combat readability, maintaining saves and synchronizing real matches across machines. A different engine, another platform, extra currencies and a larger unit roster can wait until a playtest shows a problem they would solve.
