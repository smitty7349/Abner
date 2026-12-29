# Worlds 0.2.0 public preview and 0.3.0 candidate validation

2026-12-28 · Windows x64 · Node 24 · Chrome · Corporate Synergy Solutions

## Reproducible engine tests

Build the modules and the LAN host as described in [Worlds](../features/worlds.md).

```powershell
node --test online/abner.test.mjs online/empires.test.mjs online/email.test.mjs online/rooms.test.mjs online/signin.test.mjs online/assets.test.mjs web/test.mjs
Set-Location online
pnpm typecheck
```

- Both WebAssembly suites passed. Abner covered 12 maps, team visibility, escort orders, cross-seat rejection, two accepted-order replays and a ten-minute simulation. Empires covered the five world sizes, production, restore integrity, private views, alternating turns and the 120-round result.
- Both LAN regression scenarios passed. The optional cloud transport leaves the private server available.
- The Convex package passed TypeScript checks and production schema validation.

## Online test rooms

Two independent Chrome profiles used the hosted development service. Authentication used synthetic test inboxes confined to development. The test transport and internal fixtures were removed from the project and development service before the production deployment.

- Each profile signed in with its own code and restored the account after a reload. A host invited the second browser through a room URL. The guest marked ready, and the owner launched the game.
- Empires accepted a production order, alternated turns, and rejected a deliberately out-of-turn request. A full 120-round campaign ended in a draw. Both account records showed one draw, 120 culture and 120 rounds after a fresh load. The guest left the finished game. The owner's rematch lobby retained only the owner.
- A separate four-seat test with AI restored a 38,616-byte Epic campaign checkpoint and passed control to the second human. Abner published separate views and advanced its simulation clock.
- An Abner browser match trained an engineer. After both browsers disconnected, both were able to sign back into the running battle with the engineer still present.

## Public service

The production Convex backend accepted the schema and installed the Better Auth component. The public Vercel alias and invite URL served the application without Vercel authentication. All 14 published files matched the 0.2.0 production build byte for byte. Initial sign-in requests exposed a false success on malformed provider credentials. After trimming whitespace and checking the delivery receipt, a failed transport returned 503 in development. One real production email reached the requested inbox. The browser authenticated, restored the session after reload and signed out.

## Candidate

The Abner match completed ten minutes including both server handoffs. Both accounts recorded one draw. The HTML email was checked at 390 and 728 pixels. A separate development message with embedded artwork was delivered to the requested inbox. Automated mail tests cover the fallback, escaping, receipt and failure cases.

The compressed roster is 751,783 bytes, down from 6,628,964. A test compares the decompressed file with the original mesh data. The hash in its URL changes when the file changes. The game only preloads it for Abner.

Local Chrome stress tests on Windows measured Abner at 26.4 FPS before and 60 FPS after caching scenery at overview scale on Starfall with 200 moving tanks. Tactical panning rose from 33 to 60 FPS. Distant objects use a resampled layer. On a fully revealed 96 × 61 Empires world at 1440 × 710, average CPU paint time went from 114.6 to 4.1 ms for a pan and 82.9 to 3.5 ms for zoom. A separate 1920 × 950 test with unusually dense coastal detail still took about 55 ms at some scales. These are local rendering tests and do not measure network latency.

## Practice, rule selection and progression

Two separate signed-in Chrome sessions loaded the 0.3.0 candidate against development Convex. In Empires, practice progressed before the second browser joined. The same invitation returned both players to the lobby. Both took turns in a new 60-round campaign with 500 credits and 100 ore. In Abner, the guest replaced AI practice with a lobby, then both started a new 15-minute, 8,000-point match with five outposts, 2,000 metal and 125% pace. The host trained an engineer. The guest saw both sets of settings without horizontal overflow at 395 pixels. The closed matches and practices earned no XP. Both sessions signed out. The development test inbox was removed and the standard transport restored.

Offline tests exercise the registered room handlers with simulated storage, authentication and scheduling. They cover guest admission in all three practice phases, stale commands, game presets, expiration, departure and stale guest removal. They verify that wins, draws and losses grant XP only in completed multiplayer matches, and that career ranks only affect opted-in rooms. The live development check then completed two 60-round draws. The second account saw 150 XP and successfully trained Logistics. It retained 150 XP after an abandoned Abner game. Both browsers signed out. Separate local Chrome layout checks at 320, 768 and 1,400 pixels found no horizontal overflow in either custom form or waiting room.

Three local Epic Empires simulations with three Hard AI nations reached outcomes at rounds 49, 57 and 68. Maximum local restore, end-turn, save and view time was 364 ms across those runs. This does not measure hosted execution time.

## Long games and session safety

One 30-minute local Abner stress match on Starfall with three Hard opponents, 20 outposts and 150% pace reached the same final state using both step sizes. Rebuilding at 28 minutes took nearly 12 seconds locally. The replacement now does that work while the previous runner still owns the game. An isolated Convex development test launched a replacement from that late journal and a short final interval. The first test stopped at 32 seconds, before confirming frames. A longer test saw the replacement publish at 1,680.9 and 1,684.5 seconds of game time. The room tests separately check the atomic transition and delayed orders. This is a synthetic late handoff, not a timed network test of an entire 30-minute match.

The desktop scenario suite passed with a mixed human/AI payout test. Seven sign-out tests with the installed cross-domain plugin cover retries after a 503, offline behavior, missing credentials, a replacement login and a JWT refresh in another tab. Two tests reproduced the same-login refresh failure before the session comparison changed. A separate regression test reproduced an older runner continuing to publish after sending its journal. All three passed after the fixes.

## Development deployment

A clean Windows build of c117095 passed 40 tests, including the two LAN game scenarios, plus the Convex type check. The protected Vercel alias served version 0.3.0 at the invitation route. All 14 served files matched the local build byte for byte. Production remained on 0.2.0 during validation. Check for active Abner battles again immediately before promoting this version.

## Limits

Testing did not exercise eight simultaneous rooms, international network latency, physical mobile devices, provider outages or every permutation of team sizes and late-game orders. The public preview uses invitation links. Its capacity is an application setting. A load test is still needed. No QA match data was seeded into the production database.
