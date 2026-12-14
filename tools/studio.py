"""Blender proof sheet. One camera, fixed model angles, identical orthographic scale in every pair."""
import bpy as b
from mathutils import Matrix, Vector
from math import radians
from pathlib import Path
import sys
args = sys.argv[sys.argv.index('--')+1:]
out = Path(args[0]).resolve()
scale = int(args[1]) if len(args)>1 else 100
roster=[
 ('Engineer','Hover engineer','SMALL','SUPPORT'),
 ('Skimmer','Hover-raider','SMALL','LAND  01'),
 ('Kite','Interceptor','SMALL','AIR  01'),
 ('Bison','Main battle tank','MEDIUM','LAND  01'),
 ('Truck','Flak truck','MEDIUM','LAND  01'),
 ('Cutter','Patrol gunboat','SM / MED','SEA  01'),
 ('Gale','Strike gunship','MEDIUM','AIR  01'),
 ('Manta','Stealth submarine','MED / LG','SEA  02'),
 ('Escort','AA cruiser','LARGE','SEA  01'),
 ('Citadel','Command Mech','LARGE','HQ'),
 ('Lancer','Siege artillery','LARGE','LAND  02'),
 ('Ferry','Assault dropship','LARGE','AIR  01'),
 ('Tempest','Heavy bomber','LARGE','AIR  02'),
 ('Atlas','Dreadnought','MASSIVE','SEA  02'),
 ('Leviathan','Amphibious Leviathan','COLOSSAL','FLAGSHIP  03')]
comparison = len(args)>2 and args[2]=='scale'
structures = len(args)>2 and args[2]=='buildings'
if structures:
    roster=[
      ('Anchor','Command Center','4 x 4','HQ'),('Extractor','Resource extractor','2 x 2','LAND'),('Reactor','Power reactor','2 x 2','POWER'),
      ('Foundry','Land factory','4 x 4','LAND'),('Dock','Naval yard','4 x 5','SEA'),('Airfield','Airfield','4 x 3','AIR'),
      ('Core','Tech core','3 x 3','RESEARCH'),('Array','Radar array','2 x 2','LAND'),('Veil','Sensor jammer','2 x 2','STEALTH'),
      ('Depot','Forward depot','2 x 2','LAND'),('Guard','Light turret','1 x 1','LAND'),('Flak','Flak battery','2 x 2','LAND'),
      ('Rig','Offshore rig','2 x 2','SEA'),('Sonar','Sonar array','2 x 2','COAST'),('Drydock','Floating depot','2 x 2','SEA'),
      ('Buoy','Torpedo buoy','1 x 1','SEA'),('Barge','Flak barge','2 x 2','SEA'),('Float','Pontoon kit','MODULAR','SEA')]
src=next(s for s in b.data.scenes if any(ob.get('asset_id') for ob in s.objects))
b.context.window.scene=src
b.context.view_layer.update()
scene=b.data.scenes.new('Riven Sound  |  Orthographic study')
b.context.window.scene=scene
paper=scene.collection
def solid(name,hexcolor):
    m=b.data.materials.new(name)
    m.use_nodes=True
    nt=m.node_tree
    emit=nt.nodes.new("ShaderNodeEmission")
    col=[((int(hexcolor[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4)]
    emit.inputs[0].default_value=col+[1]
    nt.links.new(emit.outputs[0],nt.nodes.get('Material Output').inputs['Surface'])
    return m
navy=solid('Midnight','102737')
ink=solid('Ink text','112b3b')
muted=solid('Green text','06647a')
gray=solid('Gray text','425c6d')
sheet=solid('Background','c8d5d9')
panel=solid('Panel','f2f5f5')
grid=solid('Grid','dce6e8')
white=solid('Paper','ffffff')
accent=solid('Team swatch','03c5ef')
bold=b.data.fonts.load('C:/Windows/Fonts/segoeuib.ttf')
regular=b.data.fonts.load('C:/Windows/Fonts/segoeui.ttf')
mono=b.data.fonts.load('C:/Windows/Fonts/consolab.ttf')
def rect(x,y,w,h,mat,z=-12):
    data=b.data.meshes.new('plate')
    data.from_pydata([(x,y,z),(x+w,y,z),(x+w,y-h,z),(x,y-h,z)],[],[(3,2,1,0)])
    data.materials.append(mat)
    obj=b.data.objects.new('plate',data);paper.objects.link(obj)
    obj.visible_diffuse=False;obj.visible_shadow=False;obj.visible_glossy=False
def label(x,y,title,size,mat=ink,font=bold,align='LEFT'):
    d=b.data.curves.new('type','FONT')
    d.body=title;d.font=font;d.size=size
    d.align_x=align;d.align_y='CENTER'
    d.materials.append(mat)
    o=b.data.objects.new(title,d);o.location=(x,y,-8)
    o.visible_diffuse=False;o.visible_shadow=False
    paper.objects.link(o)
width=39
extra=6.76 if structures else 0
height=22.85 if comparison else 39+extra
rect(0,39,width,height,sheet,-15)
rect(0,39,39,3.68,navy,-14)
rect(.64,38.32,.135,2.27,accent)
label(1.12,37.75,'ABNER    /    RIVEN SOUND',1.19,white)
label(1.16,36.49,'SCALE STUDY     /     15 MOBILE MODELS     /     ONE SHARED GRID' if comparison else 'STRUCTURES     +     12 BUILDINGS     /     5 VARIANTS     /     1 PLATFORM KIT' if structures else 'MOBILE ROSTER     +     15 MODELS     /     30 ORTHOGRAPHIC VIEWS',.46,accent,mono)
label(38.29,37.92,'SHAPE & SCALE     /     FIELD GUIDE   03' if comparison else 'SHAPE & SCALE     /     FIELD GUIDE   02' if structures else 'SHAPE & SCALE     /     FIELD GUIDE   01',.46,white,mono,'RIGHT')
label(38.29,37.12,'Orthographic plan   /   all noses up' if comparison else '45° three-quarter   +   vertical plan',.48,white,regular,'RIGHT')
label(38.29,36.43,'Each grid square measures one Blender unit.' if comparison else 'One scale per pair. Each bar measures 1 Blender unit.',.421,white,regular,'RIGHT')
if comparison:
    ratio=.535
    rect(.45,34.86,38.1,17.47,panel,-13)
    for n in range(71):
        rect(.77+n*ratio,34.86,.012,17.47,grid)
    for n in range(33):
        rect(.45,34.68-n*ratio,38.1,.012,grid)
    rect(28.37,34.86,.09,17.47,sheet)
    for y in (29.69,24.35):
        rect(.45,y,27.96,.085,sheet)
    label(.52,16.74,'SPAN    /    LONGEST HORIZONTAL DIMENSION IN BLENDER UNITS',.38,ink,mono)
    label(32.4,16.74,'10 BU',.4,muted,mono,'RIGHT')
    for j in range(10):
        rect(32.81+j*ratio,16.83,ratio,.17,ink if j%2==0 else muted)
for i,(tag,title,size,domain) in enumerate(roster):
    root=src.objects[tag]
    verts=[];faces=[];materials=[];indices=[]
    for o in root.children_recursive:
        if o.type!='MESH':continue
        mat=root.matrix_world.inverted()@o.matrix_world
        start=len(verts)
        verts.extend(mat@v.co for v in o.data.vertices)
        for poly in o.data.polygons:
            m=o.data.materials[poly.material_index]
            if m not in materials:materials.append(m)
            indices.append(materials.index(m))
            fs=[start+j for j in poly.vertices]
            faces.append(fs if mat.determinant()>0 else fs[::-1])
    mesh=b.data.meshes.new(tag)
    mesh.from_pydata(verts,[],faces)
    for m in materials:mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',indices)
    if comparison:
        row,col=divmod(i,5)
        cx=.48+(col+.5)*27.84/(4 if row==2 else 5)
        y,base=[(32.74,30.18),(27.51,24.84),(21.39,17.91)][row]
        if tag=='Leviathan':cx,y=33.5,26.62
        lo,hi=[Vector(f(p[k] for p in verts) for k in range(3)) for f in (min,max)]
        obj=b.data.objects.new(tag+' | shared scale',mesh)
        paper.objects.link(obj)
        obj.location=Vector((cx,y,0))-ratio*(lo+hi)*.5
        obj.scale=(ratio,)*3
        label(cx,base+.29,title,.50 if tag!='Leviathan' else .61,ink,bold,'CENTER')
        label(cx,base-.096,f'{size}   /   {max(hi.x-lo.x,hi.y-lo.y):.2f}',.33,muted,mono,'CENTER')
        continue
    x=.44+(i%3)*12.8
    y=34.91-(i//3)*6.76
    rect(x,y,12.5,6.46,panel,-13)
    rect(x,y,.085,.99,muted)
    label(x+.33,y-.47,f"{i+1:02d}",.47,muted,mono)
    label(x+1.02,y-.47,title,.605,ink)
    label(x+12.13,y-.49,domain,.377,muted,mono,'RIGHT')
    rect(x+.32,y-.97,11.84,.018,grid)
    align=Matrix.Rotation(radians(180 if tag in ('Foundry','Anchor','Dock','Airfield') else 0),4,'Z')
    rotations=[Matrix.Rotation(radians(-45),4,'X')@Matrix.Rotation(radians(-135),4,'Z')@align,Matrix.Identity(4)]
    def bounds(mat):
        v=[mat@p for p in verts]
        return [Vector(f(p[k] for p in v) for k in range(3)) for f in (min,max)]
    extents=[bounds(m) for m in rotations]
    ratio=min(min(5.39/(hi.x-lo.x),4.27/(hi.y-lo.y)) for lo,hi in extents)
    for j,rotation in enumerate(rotations):
        cx=x+3.16+j*6.16
        lo,hi=extents[j]
        ob=b.data.objects.new(tag+(' | 45' if j==0 else ' | 90'),mesh)
        paper.objects.link(ob)
        ob.matrix_world=Matrix.Translation(Vector((cx,y-3.33,0))-ratio*(lo+hi)*.5)@Matrix.Scale(ratio,4)@rotation
        label(cx,y-5.96,'3/4    45°' if j==0 else 'TOP    90°',.33,gray,mono,'CENTER')
    label(x+.29,y-5.96,size,.34,muted,mono)
    base=x+12.12-ratio
    rect(base,y-5.91,ratio,.07,ink)
    for k in range(3):rect(base+ratio*k/2,y-5.83,.021,.22,ink)
    label(base-.14,y-5.96,'1',.31,gray,mono,'RIGHT')
    rect(x+6.25,y-1.28,.013,4.29,grid)
    for r in range(-3,4):
        if abs(r*ratio)>2.1:continue
        rect(x+6.66,y-3.33+r*ratio,5.35,.012,grid)
    for r in range(-15,16):
        if abs(r*ratio)>2.66:continue
        rect(x+9.32+r*ratio,y-1.24,.012,4.2,grid)
if not comparison:
    rect(.49,.79-extra,.34,.33,accent)
    label(1.02,.63-extra,'CYAN    /    TEAM PANELS',.37,muted,mono)
    legend='GRID LABELS    /    DESIGN FOOTPRINTS          PALE BLUE    /    UNIVERSAL ENERGY' if structures else 'BLENDER   5.3     /     GAME MESHES     /     01  -  03    PRODUCTION PHASE'
    label(38.52,.63-extra,legend,.354,ink,mono,'RIGHT')
scene.world=b.data.worlds.new('Sky')
scene.world.color=(.58,.68,.8)
for direction,power,clr in [((.41,-.69,-1),2.21,(1,.94,.85)),((-.5,1,-.2),1.38,(.72,.84,1))]:
    lamp=b.data.lights.new('Softbox','SUN');lamp.energy=power;lamp.angle=.29;lamp.color=clr
    key=b.data.objects.new('Softbox',lamp);paper.objects.link(key)
    key.rotation_euler=Vector(direction).to_track_quat('-Z','Y').to_euler()
cam=b.data.objects.new('Proof camera',b.data.cameras.new('Proof'))
paper.objects.link(cam)
cam.location=(width/2,39-height/2,38)
cam.data.type='ORTHO';cam.data.ortho_scale=max(width,height)
scene.camera=cam
scene.render.engine='CYCLES'
scene.cycles.samples=7
scene.cycles.use_denoising=True
scene.cycles.max_bounces=2
scene.view_settings.view_transform='Standard'
scene.render.resolution_percentage=scale
scene.render.resolution_x=3900
scene.render.resolution_y=round(height*100)
scene.render.filepath=str(out)
b.ops.render.render(write_still=True)
