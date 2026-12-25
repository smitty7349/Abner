# Empires field command

The Empires launcher starts Theater for one assault. The attacker commands the blue army. The defender uses a tactical director that considers public post ownership, available forces and visible threats. The tactical mission uses Abner's native navigation, combat, fog, terrain, Direct3D renderer and Sculta models. The two armies have fixed HQs, repair depots and flak. Each army receives four sets of reinforcements after deployment.

## Win the field

Control outposts for one point per post per second. Contested posts stop scoring while hostile capture weight matches or exceeds the owner's. Aircraft can help in combat, but only ground forces can capture. At four minutes, the attacker needs more points than the defender. Destroying the other HQ also wins immediately. The defender holds ties.

Use the squad strip, double-click a troop type, drag-select or press Q to select everyone. The selected force heads to A, B or C with 1, 2 or 3. Right-click to move or attack an identified enemy. Shift queues orders. Send surviving units to the depot with Repair at HQ. R selects local idle reserves. X stops current movement. F2 and F3 choose defense and attack stance.

Use WASD or right-drag to pan, wheel to zoom, F to focus the selection and M for the overview. H hides the bottom controls. T alternates normal and double speed. Space pauses the battle. Leaving before resolution cancels the mission and writes no outcome.

## Interface

Run `empires\battle\build.cmd` at the repository root for the self-contained `build\empires-battle\Theater.exe`. The wrapper stages the renderer in this output directory and preserves troop meshes at overview scale. It does not start the main Abner application or load profiles, music or network lobbies. Recheck the guarded header boundaries and visibility check in `renderer.py` if Abner's renderer changes.

Launch the executable with one quoted absolute path to a fresh directory containing ASCII `mission.txt`. A single row contains six space-separated integers.

```
1 seed terrain attack defense era
```

Use a positive signed 32-bit seed. The six land terrain IDs 0 through 5 map to Malachite Bay, Serpent Reach, Switchback, Copper Wells, Riven Sound and Frost Divide. Strengths 1 through 999 modify field rosters by relative advantage. Era 0 through 5 affects attacker tank upgrades and support waves. Both sides keep 35% behind the front. Surviving deployed strength accounts for the relative cost and remaining HP of each mobile unit. Any uncalled waves are still at full strength.

An accepted result writes a single ASCII row to `outcome.txt` and exits with zero. The second integer is one for a successful assault. The third is surviving attacker strength as a percentage and the fourth is the percentage of defender strength lost. The strategy game applies the result to the world. Withdrawal returns 2. Invalid input or a graphics failure returns 1.

```
1 won attackerRemaining defenderLosses
```

Run `empires\battle\verify.ps1` from PowerShell after a build. Supply `-Executable` to check the portable copy. The script exercises a hidden native window on every terrain and checks selection, camera-distance troop visibility, post orders, a full accelerated battle, results, invalid input and cancellation. Use `--screens` before the mission directory argument to run the verification with BMP captures in a fresh working directory.
