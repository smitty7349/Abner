# Multiple command seats in a private 3D room

Accepted for the local 3.7.0 candidate, 2026-12-23.

## Decision

Extend [ADR 0020](0020-private-duels.md) to two, three or four HQ slots and one opt-in spectator. Keep one host simulation, the existing common orders and a matching build on every endpoint. The host always commands the first HQ. Three or four HQs use Frontier because those maps already have the starting areas and scoring rules for independent sides or paired wings.

In a free-for-all a slot identifies a side. In pairs, alternate slots map to Alpha and Bravo. Each team's lead and wing share units, vision, resources and score. A bit per slot distinguishes a human controller from a computer. If a team has only one human, that human commands the lead. A player can redirect allied units, including an AI partner's units. When humans give conflicting orders, the normal simulation order and queue rules apply. Human allies do not get separate resource budgets.

## Protocol and visibility

Give each guest a distinct invitation. Assign the slot on the host and derive the side there. Validate orders using that side. Independent nonblocking streams carry input, feedback, readiness and snapshots. Send commanders only their own team details, identified enemies and public match state. A spectator has no team, sees active units across the field and receives no team's private queues or balances. After joining, the only spectator message the host accepts is a heartbeat.

All human commanders must ready up. When a commander drops, stop the match on detection, clear readiness and preserve the slot for its original invitation. A spectator can join late or disconnect without changing the clock. The host stays authoritative until the room closes. Keep career and checkpoint state out of private matches. No profile or save migration.

## Limits

The private network, host, guests and anyone with an invitation must be trusted. Traffic is unencrypted. An observer could relay locations to a player. There is no relay, public lobby, identity service, host migration or protection against a malicious host. Connecting separate PCs and exercising real latency remain [validation follow-ups](../validation/private-teams.md).
