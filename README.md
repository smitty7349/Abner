# Abner | Coastal skirmishes

Abner is an offline, single-player 3D strategy game for Windows x64. Start with one HQ, build an economy and command units across land, sea and air. Choose from five maps, three AI levels and six ways to play.

![Abandoned outpost on Rust Badlands](docs/frames/badlands.png)

## Build and play

Use Windows, the Visual Studio 2022 C++ desktop tools with the Windows SDK, Python 3.9 or later on PATH and a Direct3D 11 capable system. From the repository root in PowerShell, run

```powershell
.\build.cmd
.\out\Abner.exe
```

The unsigned executable contains the models, icon and shaders. It runs offline without Python or an editor. The default build uses only the source and assets in this repository. Close an older running copy before rebuilding it in place.

## Pick a match

- **Learn to play** walks through a real opening, construction, production, orders and capture. Start a fresh match when ready. Press **F1** for the field manual.
- **Riven Sound**, **Twin Narrows** and **Frost Divide** support one AI opponent. Choose Classic, Blitz, Capture the Flag, King of the Hill or HQ Siege.
- **Rust Badlands** and **Verdant Delta** open Frontier. Play against one, two or three AIs in a 20-minute free-for-all. Abandoned bases earn points over time. Income, construction, training and capture run at 65% of Classic speed. [Salt lake](docs/frames/badlands-map.png) · [Wetlands](docs/frames/delta-map.png)

## First orders

1. The Command Mech builds immediately. At a fixed Command Center, train a hover engineer and select it with **E**. Press **B**, choose Extractor and click the nearest gold diamond. Use an engineer for offshore deposits.
2. Build a power reactor and a land factory. Press **Z** to select the finished factory. Pick a batch of 1, 5 or 10, then click a unit. **Select all** splits a batch between factories. Existing units stay active during a power shortage. Production resumes when enough power is available.
3. Move the pointer toward a side or corner to pan. Hold **Ctrl** to steady the camera or press **F2** to toggle mouse panning. Scroll to zoom. **M** shows the whole map. Click your unit there to move in close.
4. Select units and right-click a beacon letter to secure it. **Q** toggles order queuing. **I** cycles idle units. **F3**, **F4** and **F5** choose Balanced, Defense and Attack.
5. Hover over a visible rival with a group selected. The [battle preview](docs/frames/forecast.png) estimates the chance of defeating that target. **G** adds a suggested idle unit. Right-click to issue the order.

[Field manual](docs/features/skirmish.md) · [Match rules](docs/frames/modes.png) · [Deployment](docs/frames/menu.png) · [Guided practice](docs/frames/learn.png) · [Power limits](docs/frames/power.png)

## 3D assets

The [Sculta workflow](docs/features/sculta.md) includes editable source, GLB exports and previews for the ore seam and mobile shield carrier. The default build packs those assets over [the base mesh library](art/roster.bin). The other 38 models retain their exported geometry. The original Blender projects and uploaded concept images stay local. The geometry recipes in [tools](tools/) and rendered studies remain available.

[Mobile units](art/Field-guide.png) · [Buildings](art/Structures.png) · [Relative scale](art/Scale.png) · [Art direction](docs/art-direction.md)

## Verification

```powershell
python tools/sculta/test_pack.py -v
.\build.cmd test
.\build.cmd matches
.\build.cmd frontier
Start-Process -FilePath "$PWD/out/Abner.exe" -ArgumentList '--verify' -Wait -WindowStyle Hidden
Get-Content build/client.txt
```

The suites cover asset packing, gameplay scenarios, 90 duels and six full Frontier games. Client verification uses the native renderer, scripts player input and writes captures under `build/`. Use `.\build.cmd quick` to reuse the last model bundle after a C++ or shader change.

This prototype has no network multiplayer, saved matches, campaign or installer. Large groups can bunch up on narrow paths. Match balance and the win estimate still need human playtesting.

[Product](docs/PRODUCT.md) · [Blueprint](docs/BLUEPRINT.md) · [Printable edition](docs/blueprint/v6.pdf) · [Design decisions](docs/decisions/) · [Development notes](docs/tasks/)
