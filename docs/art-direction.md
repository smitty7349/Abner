# Abner | Visual direction

For the standard build, see [Sculta models](features/sculta.md). The default ore seam and mobile shield carrier use those sources. The studio studies below document the earlier Blender designs.

The roster uses matte gunmetal, dark steel cavities, pale ceramic panels and chamfered edges. The `Team` material is bright cyan in the studio. The game substitutes cyan, vermilion, violet or lime according to ownership. Pale energy lights and amber industrial beacons retain their color. The submarine, bomber and jammer share a darker finish.

[Mobile study](../art/Field-guide.png) · [Building study](../art/Structures.png) · [True relative scale](../art/Scale.png) · [Opening position](../art/Home-shore.png)

The first two sheets use one scale within each pair. The common scale sheet puts all mobile units on a single grid at their actual relative sizes. The largest top-view dimension of the Leviathan is 26.81 Blender units. The Dreadnought measures 9.71. The compact grid and illustrated contact sheets guide the model silhouettes. The printed art is independent of the camera used in play.

## Shield models

Shields.blend (local `art/Shields.blend`) contains the stationary base shield and hovering carrier. The base has a broad segmented rim and central emitter. The carrier has a smaller ring over a mobile chassis. Both use the existing team material. The renderer builds the translucent field, impact flash and charge display from simulation state.

The original library and sheets retain the earlier designs. The optional Blender build imports the shield collection from the adjacent file and validates all 40 groups against [the roster](../tools/roster.txt). The two shield designs have a separate [geometry recipe](../tools/create_shields.py). Inspect the [field in play](frames/shield.png) or the [mobile model](frames/pack.png).

## Reusable concept prompts

Use a supplied reference for each design. Replace the text in square brackets with its silhouette, material zones and size from the field guide. These prompts are for developing new reference art. The delivered sheets are renders of the editable models.

### Mobile unit

> Design one original grounded hard sci-fi RTS unit named [name] in [scale] class. Its outline reads as [shape] at icon size. Translate the supplied artwork into sturdy, chamfered volumes with dark steel recesses, matte gunmetal shells and pale ceramic wear plates. Keep saturated cyan exclusively on [team panels]. Use cool white for energy and dark neutral glass. Present the same unit twice, once in a front three-quarter orthographic view with 45 degree elevation and once directly overhead with the nose pointing up. Use equal scale, the same configuration and a shared floor line. A warm soft key from the upper left and a cool rim light describe the edges. Use a clean off-white field, ample margins and no annotations, terrain or perspective distortions.

### Building and water variant

> Design one original [building] for a grounded hard sci-fi coastal RTS. Reserve [width × depth] grid cells and keep the outline of [footprint] visible from overhead. Emphasize [recognition feature] and preserve the negative space at [opening]. Use matte gunmetal, dark steel recesses, beveled ceramic armor and bright cyan only on [team panels]. Keep [energy feature] pale ice blue for every faction. Use a sloped, below-grade foundation for land or [marine platform] with identical weathered steel pontoons and paired amber marker lights for water. Show the same configuration in a 45 degree three-quarter orthographic view and a vertical plan at equal scale. Use soft upper-left lighting, a cool rim and a clean off-white field. Leave room for the scale bar. Omit text and scenery.

## Reproduce the studies with the local Blender libraries

From the project root in PowerShell, render to new files in the build folder. Change 100 to 35 for a quick proof. Each sheet uses one orthographic camera. The script rotates the model copies and measures the original mesh bounds.

```powershell
$blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
New-Item -ItemType Directory -Path build -Force | Out-Null
& $blender --background --factory-startup --disable-autoexec art/Riven.blend --python-exit-code 1 --python tools/studio.py -- build/Units.png 100
& $blender --background --factory-startup --disable-autoexec art/Riven.blend --python-exit-code 1 --python tools/studio.py -- build/Buildings.png 100 buildings
& $blender --background --factory-startup --disable-autoexec art/Riven.blend --python-exit-code 1 --python tools/studio.py -- build/Scale.png 100 scale
```

## Work on the 3D files

The original PNGs are packed reference images. The visible models use mesh geometry. The unseen sides, proportions and moving parts are interpretations of the references. At game zoom, prioritize the outline and color placement over surface scratches. Keep the outer skirt below the origin for land pieces.

1. Work on a copy of the Blender file (local `art/Riven.blend`). In the first scene, edit children under the named parent. Keep the parent name and its `asset_id`. Additional parts should be mesh children. Moving the parent across the library changes the display layout only.
2. Assign `Team` to the interchangeable panels. `Light`, `Plasma`, `Amber` and `Ore` have separate lighting behavior in the client. Update the material's viewport color as well as its shader if you change a static finish.
3. Keep integer custom property `motion` on the original moving parts. Values 1 through 4 mark the scanner sail, rotating crystal, vertical pump and truck dish. The game shader supplies the movement. The proof sheets show the rest pose.
4. Save the desired version to the project art path and run `.\build.cmd blender`. The exporter evaluates mesh modifiers and flattens the parts for the runtime. Materials, scripts and reference PNGs stay in the authoring file.
5. Scene 02 shows the two starting Command Mechs. Scene 03 preserves the populated layout as a developed base study. To stage a fresh snapshot, run the client with `--verify` from the repository root after a build. Then run the command below with a new output path. It adds a new staged scene in a separate copy of the file, preserving existing scenes.

```powershell
& $blender --background --factory-startup --disable-autoexec art/Riven.blend --python-exit-code 1 --python tools/battlefield.py -- build/battlefield.txt build/Study.blend
```

[create_library.py](../tools/create_library.py) and [infrastructure.py](../tools/infrastructure.py) contain the source geometry recipes. They are separate from the build that exports your edits. A fresh library can be made with a new destination after `--` and, optionally, a text file of image paths in the recipe's roster order. The original Blender libraries and packed references remain private.
