# Abner game versions

The title bar, deployment screen, pause menu and Windows product details show the same label. In **v0.3.1 + 21aa1747**, the part before the plus sign tells you which update you have. The eight characters after it identify the exact game inputs for troubleshooting.

## When each number changes

| Change | Example | When to use it |
| --- | --- | --- |
| Patch | v0.3.1 → v0.3.2 | Each changed game build, including fixes, balance changes, maps and improvements to existing systems |
| Minor | v0.3.10 → v0.4.0 | A deliberate gameplay milestone, such as introducing a campaign or a new way to play |
| Major | v0.4.7 → v1.0.0 | The first stable release, then a new generation of the game with significant compatibility changes |

Breakwater was the **v1.0.0** milestone for the portable offline game. Colossal Frontier is **v2.3.0**. Field Command began at **v3.0.0**. Adaptive commanders are in **v3.0.1**. Proactive scouting and per-side lessons are in **v3.0.2**. Rare Earths arrive in **v3.0.3**. Patrol lines and automatic engineer replacement arrive in **v3.0.4**. Strategic Command combines the 3.1 through 3.5 milestones into **v3.5.0** with a one-time `.\build.cmd strategic` transition from 3.0.x. Private 3D duels advance the minor version to **v3.6.0**. Private teams and spectators advance the minor version to **v3.7.0**. The next changed build defaults to **v3.7.1**. The numbers count independently. A tenth update goes from .9 to .10. A milestone resets the smaller numbers to zero.

## Packaging beside a running game

If the previous game is open, leave its executable and player files in place. Use a clean source export to compile the new version. Place a verified copy of its executable at `out/Abner-vVERSION/Abner.exe`, substituting the release number for VERSION. Run `python tools/package.py --side-by-side` and `python tools/package.py --side-by-side --check`. The same version and content checks apply. Close the old game before playing the new one.

## Building an update

Use `.\build.cmd` for ordinary updates. Use `.\build.cmd minor` or `.\build.cmd major` for the first changed build of an intentional milestone. Both milestone commands use the standard Sculta assets. Rebuilding unchanged inputs with any command keeps the current number. Simulation tests and documentation edits leave the version alone.

The [version helper](../../tools/version.py) compares the game sources, shaders, resources, icon, packed models, compiled client checks and build scripts against [version.json](../../version.json). It prepares the label before compilation and records it only after linking succeeds with the same inputs. Keep that file with the corresponding source changes so another checkout can reproduce the label. A failed compile leaves the previous number available for the retry.

Run `python tools/test_version.py -v` for the numbering checks. The native client check also verifies the title bar and captures the deployment and pause screens.
