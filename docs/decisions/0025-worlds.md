# 0025 | Internet rooms on Vercel and Convex

Accepted 2026-12-28 for the Abner Worlds preview.

## Context

The owner requested public browser multiplayer, passwordless email codes and player records for both games. They selected Corporate Synergy Solutions for both Vercel and Convex and asked to run the matches on Convex. [ADR 0024](0024-browser-rooms.md) still applies to LAN games. Its local server and file-based seat credentials stay private.

## Decision

Vercel serves a static, same-origin bundle built from the two browser clients. Only the generated files in `online/dist` go to Vercel. The original reference artwork, user saves, development data and executables stay off that host. The WebAssembly modules deploy separately to Convex.

The Convex Better Auth component manages sessions. Better Auth's [email OTP plugin](https://www.better-auth.com/docs/plugins/email-otp) supports typing a code on a different device from the one that receives the message. Convex Auth v2 documents a [magic link](https://docs.convex.dev/auth/convex-auth/methods/magic-link) for passwordless email. The deployed package is `@convex-dev/better-auth`. Resend delivers the code. It expires in ten minutes, is stored as a hash and permits five verification attempts. Send attempts are rate limited. The browser receives public deployment addresses. Credentials stay in Convex environment variables.

The verified identity owns one player profile and one room membership. A room code is an invitation. The server assigns the seat, validates orders and restricts the state stream to that seat. Each original C++ engine compiles to a WASI reactor and runs inside Convex. Neither browser supplies match results, campaign saves or a seat number to play as.

- Empires restores the campaign on demand. Each accepted change commits the private save and the public view for each seat together. Turn changes include AI actions. A stale round or inactive player cannot act.
- Abner runs 20 simulation steps per second and aims to publish five updates per second. After about 195 seconds the running action starts a successor. While the successor replays accepted orders at their original ticks, the current action continues to publish frames. One transaction assigns the new runner and gives it the remaining orders and ticks. Late commits from the previous runner are ignored. This keeps games of up to thirty minutes within bounded actions. A failed process can still interrupt a match.
- Both games write the final outcome and totals in the transaction that transitions the room to finished. Early closure and interruption earn no record. The record is private. A rematch starts a new serial and clears the previous frames and orders.

## Consequences

No player needs to run a host process. Actions, storage, subscription updates, outbound traffic and email incur provider usage. The 0.3.0 preview limits simultaneous starting and running Abner games to eight. Stored turn-based campaigns do not reserve a real-time slot. Hosts can opt into filling open seats with AI. An AI practice match keeps invitations active until a guest joins. Guest admission atomically clears practice data and advances the game serial to invalidate outstanding jobs. Practice never writes results. The server grants career XP for completed games with multiple human players. It snapshots earned skill ranks on entry, applying them only when the host enables career bonuses. There is no public matchmaking queue or competitive ranking. Results are for personal history. An owner can close an unfinished game and that makes this unsuitable for ranked play.

Measure usage and latency under concurrent four-seat loads before expanding capacity. Coordinate engine updates with live rooms. Empires snapshots depend on the compiled data layout and replay relies on consistent game rules. Only deploy compatible versions or allow existing matches to finish before release.
