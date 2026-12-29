# Private teams | Local validation

Windows x64, 2026-12-23. Candidate **v3.7.0 + a96dd409**. Sculta pack, MSVC C++17 /W4, Direct3D hardware and embedded Windows resources. The side-by-side executable matched the input fingerprint in the compiled header before the minor version was recorded.

## Checks

- Six new loopback scenarios used separate client states and nonblocking TCP sockets. These covered a four-person free-for-all, four human seats in pairs, friends vs AI, rivals with AI partners, three independent sides and a host with three AI opponents. All six included a spectator. Existing shared-army and duel checks also passed.
- Joined in reverse order, rejected a duplicate invite, checked simultaneous accepted and rejected orders, shared HQ production, fog, hidden metal and crystal balances, spectator order rejection, viewer departure and return, player disconnect, paused orders, rejoin, readiness and the final scores.
- The two-human, two-AI match with a spectator ran to the simulated 10-minute limit with 77 entities in the host state. The test samples the network several times per simulated second. The other five cases set a result directly to test distribution.
- The native client passed with `ABNER_TEST_3D_LAN=1` and `--verify` on both the staged executable and the extracted ZIP. Exercised setup, map and team controls, seat-specific invites, joining an allied HQ, issuing orders to both HQs, spectator tracking, changing camera focus, match results and restoration of local setup. Checked the setup, lobby, overview, follow and result screens.
- Gameplay scenarios passed. Separate simulation runs passed 90 standard and 50 expanded full matches, 10 standard and 30 expanded Frontier matches. Roster checks ran 15 matches with 35 controlled armies. These are offline regression tests.
- Fronts host and guest agreed at tick 12,000. Audio and all four version tests passed.
- Verified the archive SHA-256 and all three extracted player files. Isolated setup checks covered install, 3.6.0 to 3.7.0 upgrade, backup, restore, rollback, interrupted update, checksum and damaged files. Shortcut checks covered setup, version mismatch, conflicts, update and rerun. Verified the actual current and previous launch targets.

ZIP SHA-256 `827e24825fdb4c63561da927c014c558c2c01ffbc52f97f7a70f259289a2fac5`.

## Remaining checks

This is an unsigned local build. All network endpoints ran on one Windows PC. Physical LAN play, firewall prompts, wireless latency, sustained load on separate PCs, human balance and a long reconnect across machines still need playtesting. Use a trusted private network. There is no public service.

For a field test, start a 40-minute Colossal match with four commanders on separate PCs. Check visibility at opposite HQs and while capturing a contested post. Join and leave with an invited spectator. Disconnect one allied player, rejoin with the same invite and confirm everyone can resume with the same resources and final scores. Check local careers afterward.
