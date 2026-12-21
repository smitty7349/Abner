# 0014 | Command and Fronts

The Windows game keeps one build and two ways to play. Single-player uses the 3D battlefield and local saves. Fronts runs a separate ten-minute strategic board with a shared order vocabulary. The host sequences commands. Every participant simulates the game. A match records the build, starting conditions and orders for local replay with a final result check. The same build is required on every PC.

Only a host choosing to start a room opens a listener. Use a trusted private IPv4 network. The invite controls entry and the connection is unencrypted. There is no public discovery, account service or central ranking. A guest leaving can hand control to a teammate or AI. Losing the host ends the room. Competitive records require a completed game with the full roster.

Keep army usage local to the selected profile. Combine measured career results and completed Fronts reports by side. Count a shared army once, normalize the local army to the first slot and omit spectators and replays. Keep the last ten reports per source. Use the [simulation audit](../features/roster.md) separately for balancing. Production frequency alone misses delivery, repair and capture roles.

## Compatibility

Read career formats 1–3 and checkpoint formats 3–5. Write extended career format 3 for the new leader and planetary state, and format 5 for new checkpoints. Old profiles can start independent. Earlier checkpoints start with empty new systems. Keep multiplayer records separate. A player returning to an old binary should restore a pre-upgrade copy of their local data.

## Command design

Use [contextual shortcuts](../features/command.md) with visible recipe numbers. Reserve nine groups for dispatch outside recipe selection. Keep officer actions opt-in and constrained by available funds, idle helpers and production slots. Regular commands remain available. Use the existing airfield as the flight strip, the land depot as vehicle barracks and a second assembly line at the land factory for Defense Works. These choices give established bases new capabilities without requiring additional footprints or new model slots. Orbital support adds transport, recovery and a temporary shield.

This local candidate combines the command, faction, conquest, orbital and LAN milestones. Public distribution still needs multi-PC sessions, human playtesting and independent release review.
