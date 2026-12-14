"""Stage the Windows client's opening snapshot in a second Blender scene.
Pass the snapshot path and a NEW .blend output path after --. Run from the repository root.
"""
from pathlib import Path
from math import cos, sin
import bpy as b
import sys
from mathutils import Vector

snapshot, output = [Path(p).resolve() for p in sys.argv[sys.argv.index('--')+1:]]
if output.exists():
    raise FileExistsError(output)
library = next(s for s in b.data.scenes if any(ob.get('asset_id') for ob in s.objects))
b.context.window.scene=library
b.context.view_layer.update()
names = Path(__file__).with_name('roster.txt').read_text('utf8').split()
roots = {ob['asset_id']:ob for ob in library.objects if ob.get('asset_id')}
# Optional shield models live in the second library. Neither starts on the field.
assert set(names)==set(roots)|{'ShieldHub','ShieldPack'}
# Retain the initial, fully populated layout as a separate art study on upgrade.
previous=b.data.scenes.get('02  |  Riven Sound')
if previous and previous.get('snapshot') and not previous.get('hq_only'):
    previous.name='03  |  Developed base study'
    previous['snapshot']='Illustrative mid-match layout. The playable opening is in scene 02.'
field = b.data.scenes.new('02  |  Riven Sound')
field['hq_only']=True
field['snapshot'] = 'Opening layout of the skirmish. Rebuild the client from scene 01. This layout is a separate editable study.'
def group(title):
    c=b.data.collections.new(title)
    field.collection.children.link(c)
    return c
ground=group('Terrain  |  Riven Sound')
plants=group('Forests and shoals')
sides=[group('01  |  Cyan'),group('02  |  Vermilion')]
neutral=group('Beacons and ore')
lights=group('Cameras and sunlight')
def put(collection,name,data):
    o=b.data.objects.new(name,data)
    collection.objects.link(o)
    return o
def rgb(hex_value):
    return [((float(int(hex_value[i:i+2],16))/255+.055)/1.055)**2.4 for i in (0,2,4)]
def material(label,color):
    m=b.data.materials.new(label)
    m.diffuse_color=rgb(color)+[1]
    m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=m.diffuse_color
    return m
colors=[material('Opening  |  '+t,c) for t,c in [('Cyan','02bcf2'),('Vermilion','ff482e'),('Neutral','ffbf3f')]]
def mix(a,c,t):
    t=max(0,min(1,t))
    return [x*(1-t)+y*t for x,y in zip(a,c)]

lines=iter(snapshot.read_text(encoding='ascii').splitlines())
w,h=map(int,next(lines).split())
assert (w,h)==(192,120)
verts=[];coast=[];paint=[]
deep,shallow,wash,sand,pine,sage=[rgb(x) for x in ('0d4164','1ba5b4','91dad9','e3cd9c','386d54','a8b463')]
for z in range(h+1):
    for x in range(w+1):
        height,d=map(float,next(lines).split())
        verts.append((x-w*.5,h*.5-z,height))
        coast.append(d)
        wave=sin(z*6.75+sin(x*.88)+cos(2.45*x))*sin(z*3.2+x)
        u=.48+.21*sin(x*.56+cos(z*.29))+.17*cos(z*.72)+.13*sin((x+z)*.27)+wave*.06
        sea=mix(deep,shallow,1+d*.126+.08*wave)
        foam=mix(sea,wash,(d+1.3)*1.03)
        beach=mix(foam,sand,(d+.42)*1.25)
        paint.extend(mix(beach,mix(pine,sage,u),(d-.76)*.48)+[1])
faces=[];slots=[]
for z in range(h):
    for x in range(w):
        i=z*(w+1)+x
        for tri in ((i,i+w+1,i+1),(i+w+1,i+w+2,i+1)):
            faces.append(tri)
            d=sum(coast[j] for j in tri)/3
            slots.append(0 if d< -5 else 1 if d<-.65 else 2 if d<0 else 3 if d<1.58 else 4 if d<6 else 5)
mesh=b.data.meshes.new('Sound  |  Height and shore')
mesh.from_pydata(verts,[],faces)
attr=mesh.color_attributes.new(name='Shore',type='FLOAT_COLOR',domain='POINT')
attr.data.foreach_set('color',paint)
for i,(label,color) in enumerate(zip(('Channel','Shallows','Surf','Sand','Coast','Upland'),('104b70','2492a5','68b7bb','decb91','699564','7d995b'))):
    m=material('Sound  |  '+label,color)
    nt=m.node_tree
    node=nt.nodes.new('ShaderNodeVertexColor')
    node.layer_name='Shore'
    nt.links.new(node.outputs['Color'],nt.nodes.get('Principled BSDF').inputs['Base Color'])
    nt.nodes.get('Principled BSDF').inputs['Roughness'].default_value=.36 if i<3 else .96
    mesh.materials.append(m)
mesh.polygons.foreach_set('material_index',slots)
mesh.update()
put(ground,'Riven Sound  |  192 x 120',mesh)

cache={}
def combined(tag,side):
    if (tag,side) in cache:return cache[tag,side]
    root=roots[tag]
    verts=[];faces=[];materials=[];indices=[]
    for ob in root.children_recursive:
        if ob.type!='MESH' or ob.hide_render:continue
        transform=root.matrix_world.inverted()@ob.matrix_world
        start=len(verts)
        verts.extend(transform@v.co for v in ob.data.vertices)
        for f in ob.data.polygons:
            m=ob.data.materials[f.material_index]
            if m.name=='Team':m=colors[side]
            if m not in materials:materials.append(m)
            indices.append(materials.index(m))
            face=[start+j for j in f.vertices]
            faces.append(face if transform.determinant()>0 else face[::-1])
    data=b.data.meshes.new('Staging  |  '+tag)
    data.from_pydata(verts,[],faces)
    for m in materials:data.materials.append(m)
    data.polygons.foreach_set('material_index',indices)
    data.update()
    cache[tag,side]=data
    return data
for line in lines:
    kind,x,z,y,scale,yaw,side=map(float,line.split())
    tag=names[int(kind)]
    side=int(side)
    c=sides[side] if side>=0 else neutral if tag in ('Relay','Seam') else plants
    obj=put(c,'Field  |  '+tag,combined(tag,side))
    obj.location=(x-w/2,h/2-z,y)
    obj.rotation_euler.z=-yaw
    obj.scale=(scale,)*3
for team in sides:
    assert len(team.objects)==1 and team.objects[0].name.startswith('Field  |  Citadel')
field.world=b.data.worlds.new('High cloud')
field.world.color=(.44,.58,.79)
field.render.engine='CYCLES'
field.cycles.samples=12
field.cycles.use_denoising=True
field.cycles.max_bounces=3
field.render.resolution_x=1920
field.render.resolution_y=1080
field.render.resolution_percentage=100
field.view_settings.view_transform='Standard'
for label,d,power,color,size in [('Sun',(.57,-.39,-1),2.46,(1,.94,.84),.09),
                                  ('Skylight',(-1,.4,-.45),.68,(.73,.87,1),.6)]:
    sun=b.data.lights.new(label,'SUN')
    sun.energy=power;sun.color=color;sun.angle=size
    lamp=put(lights,label,sun)
    lamp.rotation_euler=Vector(d).to_track_quat('-Z','Y').to_euler()
def camera(label,target,direction,span):
    data=b.data.cameras.new(label)
    data.type='ORTHO';data.ortho_scale=span;data.clip_end=700
    obj=put(lights,label,data)
    obj.location=Vector(target)+Vector(direction).normalized()*240
    obj.rotation_euler=(-Vector(direction)).to_track_quat('-Z','Y').to_euler()
    return obj
field.camera=camera('01  |  Home shore',(-69,-36,2.2),(.73,.6,.73),25)
camera('02  |  Whole battlefield',(0,0,.5),(0,-.64,1),196)
camera('03  |  Plan',(0,0,0),(0,0,1),217)
camera('04  |  Command Mech',(-66,-36,3.5),(1,1,.85),16)
print('Staged',len(plants.objects),'landscape objects and',len(neutral.objects),'objectives and seams')
b.context.window.scene=library
b.ops.wm.save_as_mainfile(filepath=str(output),compress=True)
