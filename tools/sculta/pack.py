"""Overlay flat Sculta GLB scenes on a complete Abner mesh bundle, offline."""

import argparse
import json
import math
from pathlib import Path
import struct
from tempfile import NamedTemporaryFile


ROOT = Path(__file__).resolve().parents[2]
ROSTER = (ROOT / "tools/roster.txt").read_text(encoding="utf8").split()
ASSETS = ROOT / "art/sculta"
TAGS = {"Team": 1, "Light": 2, "Ore": 3, "Plasma": 4, "Amber": 5}
VERTEX = struct.Struct("<10f")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def records(data):
    """Validate the runtime's record boundaries, retaining original bytes."""
    require(data[:4] == b"ABN1", "Expected an ABN1 base bundle")
    offset = 4
    for name in ROSTER:
        require(offset + 4 <= len(data), f"Missing record for {name}")
        count, = struct.unpack_from("<I", data, offset)
        end = offset + 4 + count * VERTEX.size
        require(count and count % 3 == 0 and end <= len(data), f"Bad triangle list for {name}")
        yield name, data[offset:end]
        offset = end
    require(offset == len(data), "Unexpected data after last roster entry")


def parse_scene(data):
    magic, version, size, length, kind = struct.unpack_from("<4sIII4s", data)
    require((magic, version, size, kind) == (b"glTF", 2, len(data), b"JSON"), "Bad GLB header")
    end = 20 + length
    scene = json.loads(data[20:end])
    binary_size, kind = struct.unpack_from("<I4s", data, end)
    buffer = memoryview(data)[end + 8:]
    require(kind == b"BIN\0" and len(buffer) == binary_size, "Bad GLB buffer")
    require(len(scene["buffers"]) == 1 and "uri" not in scene["buffers"][0]
            and 0 <= binary_size - scene["buffers"][0]["byteLength"] <= 3,
            "Expected a single embedded buffer")
    # Sculta writes (x,z,-y) in GLB. This is already the runtime convention.
    require(scene["asset"].get("extras", {}).get("sculta_yup") is True, "Expected a Y-up Sculta export")
    nodes = scene["nodes"]
    require(scene["scene"] == 0 and scene["scenes"] == [{"nodes": list(range(len(nodes)))}]
            and len(nodes) == len(scene["meshes"]) and nodes
            and all(node["mesh"] == i and node.keys() <= {"name", "mesh"}
                    for i, node in enumerate(nodes)),
            "Use a flat Sculta scene with transforms baked into the geometry")
    return scene, buffer


def accessor(scene, buffer, index, shape):
    """Sculta emits separate tightly packed position, normal and index arrays."""
    require(0 <= index < len(scene["accessors"]), "Invalid accessor index")
    a = scene["accessors"][index]
    require(0 <= a["bufferView"] < len(scene["bufferViews"]), "Bad buffer view index")
    view = scene["bufferViews"][a["bufferView"]]
    formats = {"VEC3": {5126: "<3f"}, "SCALAR": {5123: "<H", 5125: "<I"}}
    require(a["type"] == shape and a["componentType"] in formats[shape]
            and not a.get("byteOffset") and "sparse" not in a and not a.get("normalized")
            and view["buffer"] == 0 and "byteStride" not in view, "Unsupported accessor layout")
    record = struct.Struct(formats[shape][a["componentType"]])
    start = view.get("byteOffset", 0)
    end = start + view["byteLength"]
    require(a["count"] > 0 and view["byteLength"] == record.size * a["count"]
            and 0 <= start < end <= scene["buffers"][0]["byteLength"], "Bad accessor bounds")
    return list(record.iter_unpack(buffer[start:end]))


def mesh_record(data):
    scene, buffer = parse_scene(data)
    vertices = bytearray()
    for mesh in scene["meshes"]:
        require(len(mesh["primitives"]) == 1, "Expected one primitive per Sculta part")
        part = mesh["primitives"][0]
        require(part.get("mode", 4) == 4 and 0 <= part["material"] < len(scene["materials"]),
                "Expected indexed triangles with a material")
        material = scene["materials"][part["material"]]
        color = material["pbrMetallicRoughness"]["baseColorFactor"]
        require(len(color) == 4 and color[3] == 1 and all(0 <= c <= 1 for c in color),
                "Use an opaque RGB material")
        tag = TAGS.get(material["name"], 0)
        # The shader uses the tens digit to animate individual parts.
        label, _, suffix = mesh["name"].partition("_")
        if label.startswith("motion"):
            require(label in ("motion1", "motion2", "motion3", "motion4") and suffix,
                    "Expected motion1_ through motion4_ followed by a part name")
            tag += int(label[-1]) * 10
        attrs = part["attributes"]
        positions = accessor(scene, buffer, attrs["POSITION"], "VEC3")
        normals = accessor(scene, buffer, attrs["NORMAL"], "VEC3")
        indices = accessor(scene, buffer, part["indices"], "SCALAR")
        require(len(normals) == len(positions) and len(indices) % 3 == 0, "Bad triangle data")
        require(all(abs(v) < 25 for xyz in positions for v in xyz), "Invalid position or scale")
        require(all(abs(math.hypot(*n) - 1) < .001 for n in normals), "Invalid normal")
        for (index,) in indices:
            require(index < len(positions), "Vertex index out of range")
            vertices.extend(VERTEX.pack(*positions[index], *normals[index], *color[:3], tag))
    return struct.pack("<I", len(vertices) // VERTEX.size) + vertices


def pack(base, output, assets=ASSETS):
    require(output.suffix.lower() == ".bin", "Output must be a .bin file")
    require(not output.exists() or not output.samefile(base), "Choose an output separate from the base")
    parts = dict(records(base.read_bytes()))
    files = sorted(assets.glob("*.glb"))
    require(files, f"No GLB scenes in {assets}")
    for file in files:
        require(file.stem in parts, f"Unknown roster name {file.stem}")
        try:
            parts[file.stem] = mesh_record(file.read_bytes())
        except (AttributeError, KeyError, TypeError, IndexError, ValueError, struct.error) as error:
            raise ValueError(f"{file}: {error}") from error
        print(f"{file.stem}: {(len(parts[file.stem]) - 4) // (3 * VERTEX.size)} triangles")
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = NamedTemporaryFile(dir=output.parent, delete=False)
    path = Path(temp.name)
    try:
        with temp:
            temp.write(b"ABN1")
            temp.writelines(parts.values())
        path.replace(output)
    finally:
        path.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--assets", type=Path, default=ASSETS)
    args = parser.parse_args()
    try:
        pack(args.base, args.output, args.assets)
    except (OSError, ValueError) as error:
        parser.error(str(error))
