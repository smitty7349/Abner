"""Expose Abner's existing renderer without its App, version or audio dependencies."""
from pathlib import Path

src = Path("src")
out = Path("build/empires-battle")
header = (src / "app.h").read_text(encoding="utf-8")
# The original renderer includes app.h by relative path. Keep both files in
# this target's output directory so a clean build never needs Abner's build/.
preamble = header[:header.index('#include "commander.h"')]
types = header[header.index("namespace riven {"):header.index("inline constexpr Kind deckTypes[]")]
if not all("struct " + name in types for name in ["View", "Renderer"]):
    raise ValueError("Update the Empires renderer boundary for this version of Abner")
(out / "app.h").write_text(preamble + types + "}\n", encoding="utf-8")
# Abner trades meshes for its own large-army HUD symbols at strategic zoom.
# Here the roster is bounded and the player can pick individual units anywhere.
render = (src / "render.cpp").read_text(encoding="utf-8")
cull = 'if(!menu&&!detail&&trainedUnit(e.k)&&!flagship(e.k)&&!e.experimental)continue;'
if render.count(cull) != 1:
    raise ValueError("Check troop visibility at the Theater maximum zoom")
(out / "render.cpp").write_text(render.replace(cull, ''), encoding="utf-8")
for name in ("bursts.h", "reinforcement_mesh.h", "experimental_mesh.h", "flagship_mesh.h"):
    (out / name).write_bytes((src / name).read_bytes())
