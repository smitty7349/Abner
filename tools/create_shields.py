"""Build a separate, editable pair of projection units using the Riven palette."""
from pathlib import Path
import math
import sys
import bpy

target = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
if target.exists():
    raise FileExistsError(target)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.name = "Shield systems"
collection = bpy.data.collections.new("07   Shield systems")
scene.collection.children.link(collection)
library = Path(__file__).resolve().parents[1] / "art" / "Riven.blend"
with bpy.data.libraries.load(str(library)) as (_, incoming):
    incoming.materials = ["Team", "Track", "Ink", "Alloy", "Steel", "Hull", "Plasma", "Light", "Glass", "Amber"]


def asset(name, x):
    obj = bpy.data.objects.new(name, None)
    obj["asset_id"] = name
    obj.location.x = x
    obj.empty_display_size = .18
    collection.objects.link(obj)
    return obj


def loft(material, center, profile, taper, angle=0, motion=0):
    x, y, z = center
    ca, sa = math.cos(angle), math.sin(angle)
    points = [(x + k*(a*ca - b*sa), y + k*(a*sa + b*ca), z + dz)
              for dz, k in taper for a, b in profile]
    n = len(profile)
    faces = [tuple(reversed(range(n))), tuple(range(len(points)-n, len(points)))]
    for layer in range(0, len(points)-n, n):
        for i in range(n):
            a, b = layer+i, layer+(i+1) % n
            faces.append((a, b, b+n, a+n))
    mesh = bpy.data.meshes.new(root.name + " | " + material)
    mesh.from_pydata(points, [], faces)
    mesh.materials.append(bpy.data.materials[material])
    mesh.update()
    obj = bpy.data.objects.new(mesh.name, mesh)
    obj.parent = root
    collection.objects.link(obj)
    if motion:
        obj["motion"] = motion


def plate(mat, x, y, z, width, length, h, angle=0, top=.88):
    a, b = width/2, length/2
    d = .42 * min(a, b)
    shape = [(-a+d, -b), (a-d, -b), (a, -b+d), (a, b-d),
             (a-d, b), (-a+d, b), (-a, b-d), (-a, -b+d)]
    loft(mat, (x, y, z), shape, [(0, .89), (h*.27, 1), (h, top)], angle)


def drum(mat, z, r, h, top=1, n=12, motion=0):
    shape = [(r*math.cos(i*math.tau/n), r*math.sin(i*math.tau/n)) for i in range(n)]
    loft(mat, (0, 0, z), shape, [(0, 1), (h, top)], motion=motion)


def emitter(z, scale):
    # Split illuminated hoops around a floating hexagonal lens.
    drum("Ink", z, .85*scale, .26*scale, .84)
    drum("Team", z+.25*scale, .72*scale, .1*scale)
    drum("Steel", z+.35*scale, .74*scale, .12*scale, .84)
    drum("Glass", z+.47*scale, .58*scale, .12*scale, .88)
    drum("Plasma", z+.59*scale, .46*scale, .14*scale, .87)
    drum("Light", z+.73*scale, .26*scale, .07*scale, .73)
    for j in range(3):
        for mat, rise, thick, radius in [("Team", .76, .15, .94), ("Light", .91, .04, .92)]:
            angles = [(j+i/14)*math.tau/3 for i in range(11)]
            pts = [(scale*r*math.cos(a), scale*r*math.sin(a))
                   for r, seq in [(radius, angles), (radius-.135, reversed(angles))] for a in seq]
            loft(mat, (0, 0, z+rise*scale), pts, [(0, 1), (thick*scale, 1)], motion=2)
    drum("Plasma", z+.92*scale, .045*scale, .45*scale, 8, 6, 1)
    drum("Light", z+1.37*scale, .36*scale, .08*scale, 1, 6, 1)
    drum("Plasma", z+1.45*scale, .36*scale, .45*scale, .12, 6, 1)


root = asset("ShieldHub", -3.5)
drum("Track", -.47, 2, .68, .96, 8)
drum("Alloy", .14, 1.95, .35, .81, 8)
drum("Team", .48, 1.53, .12, 1, 8)
drum("Ink", .59, 1.48, .14, .9, 8)
drum("Steel", .72, 1.29, .13, .92, 8)
for i in range(6):
    angle = math.tau*i/6
    dx, dy = math.cos(angle), math.sin(angle)
    plate("Ink", dx*1.58, dy*1.58, .12, .8, .73, .93, angle, .71)
    plate("Hull", dx*1.53, dy*1.53, .39, .85, .63, .85, angle, .69)
    plate("Team", dx*1.53, dy*1.53, 1.21, .54, .42, .12, angle)
    plate("Plasma", dx*1.5, dy*1.5, 1.33, .34, .11, .05, angle)
emitter(.84, 1.12)

root = asset("ShieldPack", 2.5)
plate("Ink", 0, 0, .19, 1.78, 2.54, .47)
plate("Alloy", 0, 0, .52, 1.64, 2.5, .37, top=.79)
plate("Hull", 0, .84, .78, 1.27, .82, .23)
plate("Glass", 0, .92, 1, .86, .39, .12)
for side in (-1, 1):
    x = side*.95
    for y in (-.72, .72):
        plate("Plasma", x, y, .08, .51, 1.09, .14)
        plate("Track", x, y, .2, .59, 1.16, .49)
        plate("Team", x, y, .61, .58, 1.12, .21)
        plate("Hull", x, y, .81, .34, .69, .08)
        for k in range(3):
            plate("Ink", x, y-.19+.19*k, .89, .25, .07, .04)
    plate("Light", x, 1.285, .42, .29, .075, .12)
    plate("Amber", x, -1.285, .42, .26, .075, .08)
emitter(.88, .82)
scene["guide"] = "ShieldHub is the base shield. ShieldPack is the mobile carrier. +Y points forward."
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(target))
