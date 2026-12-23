# Private 3D duels | Local validation

Windows x64, 2026-12-22. Candidate **v3.6.0 + 93124093**. Sculta pack, MSVC C++17 /W4 and embedded Windows resources. Built to a separate output path and checked the input fingerprint against the compiled header before recording the minor version. The earlier builds remain available.

## Passed here

- The [scenario suite](../../tests/duel.h) checked identical starting budgets, independent training and refunds, construction, deployment, captures, wins, draws and return to offline play. Existing save, career, pathing and combat checks passed.
- The [socket suite](../../tests/cooperation.cpp) ran two endpoints over TCP loopback. It covered shared co-op, independent seats, ready state, hidden contacts, enemy ownership restrictions, queue limits, transports, upgrades, disconnect, rejoin and scores on Blitz, Hill and Colossal Frontier.
- The native [room UI check](../../tests/duel_client.h) ran with ABNER_TEST_3D_LAN=1 and --verify on the linked game and on a fresh extraction. Both passed on hardware Direct3D. It exercised setup, paste through the test clipboard, live host and guest roles, training, cancellation, camera drag, hide orders, rejoin, a timed result and restored offline settings and XP. The test advances to the final clock tick with a known point difference. Normal --verify does not open the test socket.
- The simulation matrix passed 90 standard and 50 expanded full battles, 10 standard and 30 expanded Frontier games. Roster checks ran another 15 matches with 35 controlled armies. These simulations exercise the underlying game rules independently of networking.
- Fronts host and guest agreed at tick 12,000. Audio checks and four version tests passed.
- Verified all three player files against the portable archive and verified its SHA-256. Isolated 3.5.0 to 3.6.0 setup tests covered backup, restore, rollback, interrupted update, checksum and damaged files. Shortcut tests covered new setup, version mismatch, conflicts, update and rerun. Verified the actual current shortcut and previous 3.5.0 target.

ZIP SHA-256 `9cea9ce3373e6f5bb05ada20d883b418eea56b1cebddb09f925a647aa01f3c96`.

## Remaining checks

These were two endpoints on a single PC. Two physical PCs, firewall behavior, wireless latency, long human matches, balance and independent machine performance need playtesting. Try a 40-minute Colossal Frontier match with a late reconnect. Verify the two local perspectives during a contested capture, compare final scores and check that each player's career stays unchanged.

This local candidate is unsigned. It adds no public service or internet relay. Use only on a trusted private LAN.
