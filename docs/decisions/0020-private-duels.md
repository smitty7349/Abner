# Independent human seats in a private 3D battle

Accepted for the local 3.6.0 candidate, 2026-12-22.

## Decision

Extend the private host simulation in [ADR 0019](0019-strategic.md). Keep the existing shared-army skirmish and the separate Fronts board. In a duel the host owns side zero and one invited guest owns side one. Use two fixed HQs, a shared map seed, no bots and one simulation clock. Match the executable build during the handshake. The new view format and orders require both participants to upgrade.

Use a limited common order set. Both paths validate ownership, bounds, order shape, targets, resources and production on the host. Remote commands carry entity IDs. The room assigns the sender's side. Send public rules, objectives and scores, visible contacts and the recipient's own economy and queues. The guest stages the first snapshot before replacing the menu game. It never advances a second copy of the simulation.

## Lifecycle and boundaries

Both sides ready the clock. A detected loss clears readiness and freezes a duel while the host waits for the original invitation to be reused. A co-op host can continue alone. A completed game publishes the verdict and both scores. Exiting restores the local setup. Duels bypass career rewards, learning, custom operations, films and checkpoints. Existing save formats remain unchanged.

This is an opt-in, unencrypted private IPv4 connection. The host is trusted and has the full simulation in memory. A room code grants access to the guest seat, including a rejoin. Keep it private. There is no identity service, anti-cheat guarantee, dedicated server, relay or public matchmaking. A host failure loses the duel.

## Follow-up

Before expanding to more seats, run two-machine long sessions with ordinary LAN jitter, check both cameras at maximum scale, observe a contested capture from both sides and exercise late disconnects. See the [test record](../validation/private-duels.md).
