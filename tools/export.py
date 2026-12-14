"""Export Blender's evaluated meshes as little-endian triangle lists, relative to each asset root."""
from pathlib import Path
import bpy
import math
import struct
import sys

names = Path(__file__).with_name('roster.txt').read_text('utf8').split()
bpy.context.window.scene=next(s for s in bpy.data.scenes if any(ob.get('asset_id') for ob in s.objects))
shields = Path(bpy.data.filepath).with_name('Shields.blend')
with bpy.data.libraries.load(str(shields)) as (_, incoming):
    incoming.collections = ['07   Shield systems']
bpy.context.scene.collection.children.link(incoming.collections[0])
bpy.context.view_layer.update()
roots = [o for o in bpy.context.scene.objects if o.get("asset_id")]
if sorted(o["asset_id"] for o in roots) != sorted(names):
    raise ValueError("Keep one parent for each asset_id listed in tools/roster.txt")
target = Path(sys.argv[sys.argv.index("--")+1])
target.parent.mkdir(exist_ok=True, parents=True)
data = bytearray(b'ABN1')
graph = bpy.context.evaluated_depsgraph_get()
for name in names:
    root = next(o for o in roots if o["asset_id"]==name)
    transform = root.matrix_world.inverted()
    vertices = bytearray()
    for part in root.children_recursive:
        if part.type != "MESH" or part.hide_render:
            continue
        obj = part.evaluated_get(graph)
        mesh = obj.to_mesh()
        mat = transform @ obj.matrix_world
        mesh.transform(mat)
        if mat.determinant()<0:
            mesh.flip_normals()
        mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            if tri.area < 1e-9:
                continue
            m = mesh.materials[tri.material_index] if mesh.materials else None
            color = tuple(m.diffuse_color[:3]) if m else (.5,.5,.5)
            # Appended Blender materials may get a numeric suffix, e.g. Team.001.
            key = m.name.split('.')[0] if m else ''
            tag = {'Team':1,'Light':2,'Ore':3,'Plasma':4,'Amber':5}.get(key,0)
            tag += 10*int(part.get("motion",0))
            nx,ny,nz = tri.normal
            for vi in tri.vertices:
                x,y,z = mesh.vertices[vi].co
                if not all(math.isfinite(v) and abs(v)<25 for v in (x,y,z)):
                    raise ValueError(f"Unexpected vertex in {name}")
                vertices.extend(struct.pack('<10f',x,z,-y,nx,nz,-ny,*color,tag))
        obj.to_mesh_clear()
    if not vertices:
        raise ValueError(f"Empty asset {name}")
    print(f"{name:10} {len(vertices)//120:5} triangles")
    data.extend(struct.pack('<I',len(vertices)//40))
    data.extend(vertices)
target.write_bytes(data)
print("Wrote",len(data),"bytes")
