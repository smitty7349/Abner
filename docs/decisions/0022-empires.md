# A separate campaign and an isolated tactical engine

Accepted for the local Abner Empires 1.0.0 candidate on 2026-12-24.

## Decision

Keep the turn-based game under `empires/` in the existing Windows repository. Build separate x64 executables with C++17, Direct2D, DirectWrite, Direct3D and the Sculta roster already in the project. This keeps the 3.7 application, product metadata, controls, private rooms and player files on their existing lifecycle. The web defaults do not apply to the native game.

The campaign owns one deterministic world, an initiative order and a saved generator state. Manual and automatic saves live in their own local app data directory. A versioned format checks length, checksum, field bounds and late records before replacing live state. The checksum detects accidental damage. There is no competitive trust boundary between local players.

Each local human receives the same order rules. The first player chooses a nation. Subsequent seats wrap in order. Teams share vision and victory. Separate human turns use a handoff screen on one machine. A seat can negotiate with humans or computer rivals. Private real-time Abner sessions do not participate in the turn system.

## Tactical integration

The campaign launches Theater only for an explicit attack, using a fresh directory with six integer inputs. Theater uses the existing Abner simulation, navigation, effects, models and renderer. A build-time adapter selects the renderer interface and keeps tactical troops visible at maximum zoom. It fails if the expected source boundary changes. No game source is rewritten. The tactical engine has its own command interface and mission rules. An AI controls the defense.

Only a completed encounter with a successful exit and a valid result spends the strategic order. The campaign applies casualties, control and city damage, then saves. Withdrawal does not modify the turn. See the [mission interface](../../empires/battle/README.md).

## Limits

The campaign has an offline local scope. Builds are unsigned. A headless simulation can evaluate strategic outcomes and numerical balance. It cannot establish that the game is balanced for human play. See [local validation](../validation/empires.md).
