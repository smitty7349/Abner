# Private browser rooms

Accepted for the local preview on 2026-12-28. Extends [private duels](0020-private-duels.md) and the [Empires campaign adapter](0023-empires-android.md).

## Decision

Keep authoritative simulation on one Windows host. A small Node HTTP service serves fixed local assets and runs one headless C++ child process per match. It uses the repository's existing MSVC and Sculta build. No third-party browser libraries, database, hosted service or runtime credential are required. The clients use JavaScript modules and Canvas. This choice preserves the native game logic and avoids maintaining a second rules implementation.

The host assigns seats using random bearer tokens separate from the shareable room code. Commands and per-player streams use same-origin POST requests. Match numbers reject stale orders. The Abner clock drives the original Frontier simulation and sends filtered views with radar contacts. Follow uses the existing friendly target movement rules, catches cycles and bypasses automatic boarding. The native desktop control and browser control share this check. Empires uses the campaign engine with a view per human, an active-seat requirement, a round check and serialized changes. The room adapter accepts no uploaded saves or tactical results.

## Consequences

Local-only binding is the default in source. The launcher enables private IPv4 play explicitly. A room runs in memory until closed, expired or the host stops. A browser profile retains seat keys to reconnect. Games are suspended for disconnected players, with a limit of eight running rooms per host. Public play would need separate hosting, HTTPS, identity and access controls, abuse protections, persistence and load tests.
