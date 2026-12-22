# Strategic Command and shared 3D control

Accepted for the local 3.5.0 candidate, 2026-12-21.

Retain the native C++17, Direct3D and Sculta client, local profiles, skirmish selection and existing Fronts board. Combine the requested 3.1 through 3.5 scope in a single build. The next changed build returns to ordinary patch numbering.

## Battle state and persistence

Keep command decisions, diplomacy and the changed battlefield in the host simulation. Store this state in checkpoint format 17 when needed. Read earlier supported versions with the new systems inactive. Store reusable battalion plans separately by local profile and group. An active battle owns its reinforcements. A saved plan needs explicit deployment in a fresh match.

Keep the lightweight journal and challenge codes. Add a separate, build-specific recording with compressed snapshots and simulation between them. Cache the initial map while reviewing to avoid rebuilding large terrain on each seek. Never rely on cross-build simulation determinism. Takeover practice and custom operations do not grant XP. Scenario mastery reads the existing commander totals without feeding practice results back into those totals.

## Optional network room

Extend the offline scope with one optional 3D teammate on the private LAN. The host simulates a single shared army and decides legality and costs. The guest controls a camera and sends selected-unit requests. The wire view excludes unidentified enemy units. Keep the socket out of saves and recordings. A guest disconnect leaves the host in control.

Use a different TCP port from Fronts. Require matching builds and a private invitation. The transport is unencrypted. Trust both endpoints. Limit this mode to a trusted private network. Independent remote factions, public discovery, matchmaking and server hosting remain outside the candidate.

See the [player guide](../features/strategic-command.md) and [check record](../validation/strategic-command.md).
