# Strategic Command | Local validation

Windows x64, 2026-12-21. Candidate **v3.5.0 + d077ff4d**. The earlier executable was running. The build used the standard MSVC C++17 /W4 and Sculta pipeline with a separate output path. The game input fingerprint matched the compiled header and version record.

## Checks on this machine

- Native hardware Direct3D verification passed on the linked game and again on a separate extraction of the portable ZIP. Checked the command panel, battalion editor, night rendering and crossing, diplomacy, custom deployment and undo, stage completion, recording, perspective, seek, analysis and takeover. Practice completion left XP unchanged.
- The scenario suite passed, including new [battalions](../../tests/battalions.h), [terrain and supply](../../tests/living.h), [diplomacy](../../tests/diplomacy.h) and [mastery](../../tests/mastery.h) assertions. Existing economy, route, compatibility and progression checks ran alongside these.
- Automated matches passed in four runs. There were 90 standard and 50 expanded full duels, plus 10 standard and 30 expanded Frontier games. Separate roster coverage ran 15 matches with 35 controlled armies. These checks exercise match completion. Human challenge and faction balance still need playtesting.
- [3D co-op](../../tests/cooperation.cpp) passed over TCP loopback. The check exercised a rejected invitation, unit visibility, weather, craters, a friendly effect, ownership checks, patrolling, training, reconnect and the final result. The separate Fronts host and guest reached tick 12,000 with matching checksums. Audio checks passed.
- All four Python version tests passed. Package validation, SHA-256 comparison and byte comparisons of the extracted executable and two player files passed. The isolated setup suite with 3.0.4 and 3.5.0 passed install, update, backup, restore, rollback, interruption, checksum and damaged file tests.

## Performance sample and limits

A development benchmark of the replay codec sampled snapshots every ten seconds through tick 20,000. On the Colossal map with 977 entities at the final sample, average snapshot write time was 5.46 ms. The first restore took about 364 ms. Sampled later restores took 31 to 47 ms with the map cached. Seeking can include additional simulation work. Frame rates on other PCs, long human sessions, two physical LAN PCs, latency and Wi-Fi interruptions remain unverified.

This is a local candidate. Keep the matching executable for saved operations and films. No public build, store submission or hosted service was created.
