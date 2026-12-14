# Sculta models in Abner

Two Sculta models ship in the default build. The [mobile shield carrier](../../art/sculta/ShieldPack.sculta) rides on four hover pods. Its three floating arcs and central lens rotate independently. The carrier keeps the original dimensions, team colors and lighting roles. The game draws the shield around it.

![Sculta preview of the mobile shield carrier](../../art/sculta/ShieldPack.png)

The [ore seam](../../art/sculta/Seam.sculta) marks an unoccupied metal deposit. Zoom in to see five gold crystals on an octagonal survey ring. The strategic view still uses the gold diamond.

![Sculta preview of the ore seam from the front, right, top and isometric views](../../art/sculta/Seam.png)

## Build offline

The original Blender project files and their embedded references stay local. Only the optional Blender export requires those libraries.

Close the game and run these commands from the project root in PowerShell. The [carrier GLB](../../art/sculta/ShieldPack.glb) and [seam GLB](../../art/sculta/Seam.glb) are ready to use. This path requires Python 3.9+ and the [Windows C++ build tools](../../README.md). It runs without either 3D editor, Node.js or a network connection.

```powershell
python tools/sculta/test_pack.py
.\build.cmd
.\out\Abner.exe
```

The default command and `.\build.cmd sculta` both run the [packer](../../tools/sculta/pack.py). It reads the [base roster](../../art/roster.bin), replaces each matching asset in memory, then writes `build/abner.bin` for embedding. The other 38 models keep their original bytes from the existing Blender export. New Blender edits only reach this path when the base bundle is refreshed. Use `.\build.cmd blender` to rebuild the original Blender roster alone. The `quick` command reuses the last packed bundle.

## Edit either model

Edit the `.sculta` source and regenerate its GLB before rebuilding. The [Sculta MCP setup guide](https://sculta.org/guides/sculta-mcp-setup/) explains how to connect an MCP client. The local server command for the tested version is `npx -y -p sculta-3d@0.4.6 sculta-mcp`. With the repository root as the working directory, pass the text of `Seam.sculta` to `eval` with `strict=true`, `scene=true` and `out=["art/sculta/Seam.glb"]`. Use `inspect` on the part named `crown` to check the main crystal. Use a fresh session for each model to keep their parts separate.

The [CLI](https://sculta3d.com/mcp-setup/) can produce the same geometry without an MCP client. The following commands use Node.js 18+ and npm. The first run may download Sculta into the npm cache. Each export replaces a GLB and its four-view preview.

```powershell
npx -y -p sculta-3d@0.4.6 sculta eval --strict --scene --out art/sculta/Seam.glb --render art/sculta/Seam.png --view quad --size 512 art/sculta/Seam.sculta
npx -y -p sculta-3d@0.4.6 sculta eval --strict --scene --out art/sculta/ShieldPack.glb --render art/sculta/ShieldPack.png --view quad --size 1024 art/sculta/ShieldPack.sculta
.\build.cmd sculta
```

Keep `--scene` so the export includes every part. All 10 seam parts and 31 carrier parts pass strict geometry checks. Assembly lint flags separate shells, floating elements and overlapping parts. The crystal cluster intersects the bed by design, and the carrier’s halo floats above the emitter.

## Add another model

1. Give the GLB an exact [roster name](../../tools/roster.txt), such as `Engineer.glb`. Put it in `art/sculta` with its editable source. Each file replaces one complete model. Movement, costs and collision sizes still come from the game.
2. Author with Z up, +Y forward and ground at zero. Keep each local coordinate between −25 and 25, exclusive. Sculta converts the axes for the renderer on export. Use a flat scene with independent, opaque, indexed parts. The bridge reads positions, normals and solid colors. It does not import textures, animation clips, lights, parent transforms or rigs.
3. Use `mat("Team",color=(.01,.77,.94))` for player colors. The game also recognizes `Light`, `Ore`, `Plasma` and `Amber`. Other material names retain the exported base color.
4. To animate a part with the existing shader, prefix its Sculta name with `motion1_` for scanner rotation, `motion2_` for crystal rotation, `motion3_` for vertical pumping or `motion4_` for the truck dish pivot. For example, `motion2_gem` spins around the model origin. Leave the prefix off for stationary parts.

To test a set of exports separately, put them in a folder and pass its path to `python tools/sculta/pack.py art/roster.bin build/test.bin --assets PATH`. The packer rejects unknown roster names and validates geometry before replacing the output. This command leaves the game executable unchanged.
