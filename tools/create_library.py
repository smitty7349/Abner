"""Recreate the original library in a NEW location. Never overwrites the artist's file."""
import math
from math import cos, sin, tau
from pathlib import Path
import sys
import bpy as b
from mathutils import Vector

out = Path(sys.argv[sys.argv.index("--")+1]).resolve()
if out.exists():
    raise FileExistsError(out)
out.parent.mkdir(exist_ok=True, parents=True)
b.ops.wm.read_factory_settings(use_empty=True)
scene = b.context.scene
scene.name = '01  |  Model library'
palette = {}
for name, hexcolor in {
    'Alloy':'566877','Hull':'aebbc6','Steel':'8babb7','Ink':'192b40','Track':'2d4659',
    'Plasma':'73efff','Amber':'ffae43','Glass':'0d5368','Team':'03c5ef','Light':'deedf1','Gold':'bfc5c5',
    'Red':'fb5434','Pine':'195653','Leaf':'297462','Tip':'62a268',
    'Bark':'694a3b','Stone':'747d80','Cap':'a9aaa0','Ore':'f1b643',
}.items():
    m = b.data.materials.new(name)
    m.diffuse_color = [((int(hexcolor[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4)] + [1]
    m.roughness = .48
    m.metallic = .12
    m.use_nodes=True
    shader = m.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value = m.diffuse_color
    shader.inputs['Roughness'].default_value = .49
    shader.inputs['Metallic'].default_value = .15
    if name in ('Amber','Plasma','Light'):
        shader.inputs['Emission Color'].default_value = m.diffuse_color
        shader.inputs['Emission Strength'].default_value = 1.12 if name=='Plasma' else .52
    palette[name] = m
for name in ['01   Vehicles','02   Fleet','03   Air wing','04   Infrastructure','05   Field systems','06   Landscape','Titles']:
    c=b.data.collections.new(name)
    scene.collection.children.link(c)
groups=list(scene.collection.children)
index=0

def model(tag, label):
    global root, collection, index
    row, col = divmod(index, 4)
    if index < 12:
        x,y = col*8 - 30, 13-row*11
        group=row
    elif index<24:
        row,col = divmod(index-12, 4)
        x,y = 3+col*8, 13-row*11
        group=3+(index>=18)
    else:
        row,col = divmod(index-24, 7)
        x,y = col*8-30, -19-row*8
        group=0 if tag=='Engineer' else 4 if index<30 else 5
    if tag=='Leviathan':
        x,y,group=40,0,1
    index+=1
    collection=groups[group]
    root=b.data.objects.new(tag,None)
    root.empty_display_type='CIRCLE'
    root.empty_display_size=.25
    root['asset_id']=tag
    root.location=(x,y,0)
    collection.objects.link(root)
    curve=b.data.curves.new(label,'FONT')
    curve.body=label.upper()
    curve.align_x='CENTER'
    curve.size=.4
    curve.space_character=1.2
    curve.materials.append(palette['Ink'])
    title=b.data.objects.new(label+' | label',curve)
    title.location=(x,y-(14 if tag=='Leviathan' else 5.16 if tag=='Atlas' else 3.71),0)
    groups[-1].objects.link(title)

def mesh(mat, verts, faces):
    data=b.data.meshes.new(root.name+' | '+mat)
    data.from_pydata(verts,[],faces)
    data.materials.append(palette[mat])
    data.update()
    o=b.data.objects.new(data.name,data)
    o.parent=root
    collection.objects.link(o)
    return o

def loft(mat, x,y,z, outline, layers):
    n=len(outline)
    v=[(x+i*scale,y+j*scale,z+h) for h,scale in layers for i,j in outline]
    f=[tuple(reversed(range(n))),tuple(range(len(v)-n,len(v)))]
    for k in range(0,len(v)-n,n):
        for i in range(n):
            a=k+i; d=k+(i+1)%n
            f.append((a,d,d+n,a+n))
    return mesh(mat,v,f)

def box(m,x,y,z,w,d,h,c=.08,t=.96):
    w/=2; d/=2
    c=min(w*.85,d*.85,c)
    pts=[(-w+c,-d),(w-c,-d),(w,-d+c),(w,d-c),(w-c,d),(-w+c,d),(-w,d-c),(-w,-d+c)]
    return loft(m,x,y,z,pts,[(0,1),(h,t)])

def tube(m,x,y,z,r,h,t=.9,n=10):
    return loft(m,x,y,z,[(r*cos(tau*i/n),r*sin(tau*i/n)) for i in range(n)],[(0,1),(h,t)])

def fin(m,sign,x,y,z,pts,h):
    coords=[(sign*i,j) for i,j in pts]
    if sum(i*v-j*u for (i,j),(u,v) in zip(coords,coords[1:]+coords[:1]))<0:
        coords.reverse()
    return loft(m,x,y,z,coords,[(0,1),(h,.97)])

sides=(-1,1)
def pod(x,y,z,r):
    tube('Ink',x,y,z,r,.25)
    tube('Team',x,y,z+.24,r*.9,.16)
    tube('Light',x,y,z+.4,r*.56,.02)

def glass(x,y,z,w,d):
    box('Ink',x,y,z,w,d,.13,.18,.85)
    box('Glass',x,y,z+.12,w*.83,d*.82,.16,.12,.65)
    box('Light',x,y+d*.2,z+.27,w*.38,.06,.02)

def crest(x,y,z,w):
    for s in sides:
        fin('Hull',s,x,y,z,[(0,.32*w),(.4*w,0),(.4*w,-.2*w),(0,.08*w)],.025)

def link(m,a,bp,r,t=1,n=8):
    v=Vector(bp)-Vector(a)
    obj=tube(m,0,0,0,r,v.length,t,n)
    obj.location=a
    obj.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    return obj

def ribs(x,y,z,w,count):
    for i in range(count):
        box('Ink',x,y-i*.095,z,w,.056,.029,.01)

model('Skimmer','Hover raider')
dart=[(0,1.6),(-.45,.37),(-.49,-.67),(-.23,-1.19),(.23,-1.19),(.49,-.67),(.45,.37)]
loft('Ink',0,0,.15,dart,[(0,.78),(.15,1),(.24,.94)])
loft('Alloy',0,0,.375,dart,[(0,.96),(.15,.81)])
fin('Team',1,0,0,.53,[(0,1.32),(.13,.81),(-.13,.81)],.035)
box('Track',0,-.24,.48,.59,1.24,.21,.24,.7)
glass(0,-.1,.62,.41,.74)
for s in sides:
    fin('Ink',s,0,0,.23,[(.32,.49),(.85,1.11),(1.07,1.09),(.73,.02),(.32,-.34)],.095)
    fin('Steel',s,0,0,.32,[(.38,.51),(.88,1.12),(1.05,1.08),(.68,.08),(.4,.05)],.039)
    fin('Team',s,0,0,.364,[(.89,1.09),(1.05,1.08),(.77,.26),(.73,.27)],.024)
    fin('Alloy',s,0,0,.28,[(.57,-.11),(1.38,-.81),(1.33,-1.18),(.39,-.8)],.108)
    fin('Team',s,0,0,.38,[(.76,-.36),(1.38,-.82),(1.33,-1.16),(1.19,-.95)],.046)
    box('Ink',s*.54,-.48,.27,.43,1.57,.38,.18,.86)
    box('Alloy',s*.54,-.54,.63,.38,1.32,.09,.16)
    box('Team',s*.54,.042,.69,.36,.19,.059)
    box('Light',s*.54,.25,.36,.24,.15,.21)
    box('Light',s*.54,-1.25,.34,.27,.09,.23)
    ribs(s*.54,-.61,.72,.22,4)
    link('Ink',(s*.072,.49,.61),(s*.072,1.21,.61),.043)
    link('Steel',(s*.072,.5,.61),(s*.072,.86,.61),.055)
    link('Steel',(s*.54,-.58,.69),(s*.67,-1.07,1.15),.115,.15,5)
tube('Track',0,.52,.52,.18,.11)

model('Bison','Main battle tank')
box('Ink',0,0,.14,1.86,2.54,.53,.29)
box('Alloy',0,0,.65,1.72,2.58,.23,.28,.87)
for s in sides:
    x=s*.97
    for j in sides:
        y=j*.81
        box('Ink',x,y,.035,.68,1.38,.62,.19)
        box('Alloy',x,y,.58,.74,1.45,.29,.14,.8)
        box('Team',x+s*.22,y,.75,.19,1.16,.16)
        box('Steel',x-s*.07,y,.87,.34,.93,.039)
        for i in [-.44,0,.44]:
            link('Track',(x,y+i,.32),(x+s*.36,y+i,.32),.212)
            link('Alloy',(x+s*.36,y+i,.32),(x+s*.38,y+i,.32),.115)
    box('Light',x,1.5,.55,.32,.055,.11)
tube('Ink',0,-.07,.83,.83,.16)
box('Team',0,-.18,.97,1.86,1.82,.44,.41,.69)
box('Steel',0,-.18,1.41,1.24,1.19,.058,.22)
tube('Alloy',-.31,-.44,1.48,.246,.084)
ribs(.3,-.24,1.47,.32,5)
box('Track',0,1.27,1.11,.37,1.96,.25)
for s in sides: box('Steel',s*.127,1.37,1.36,.113,1.79,.091)
box('Light',0,1.37,1.36,.091,1.7,.07)
box('Alloy',0,2.29,1.07,.44,.43,.41)
box('Ink',0,2.5,1.17,.25,.08,.19)

model('Truck','Flak truck')
box('Track',0,0,.29,1.53,3.86,.45,.17)
box('Alloy',0,-.79,.67,1.77,2.26,.25,.1)
for s in sides:
    for y in (-1.35,-.38,1.31):
        link('Ink',(s*.58,y,.44),(s*.99,y,.44),.43,1,12)
        link('Alloy',(s*.985,y,.44),(s*1.02,y,.44),.282)
        link('Track',(s*1.02,y,.44),(s*1.05,y,.44),.141)
    box('Steel',s*.81,-.82,.9,.081,1.92,.18)
    box('Light',s*.53,1.92,.68,.31,.09,.11)
box('Team',0,1.2,.72,1.58,1.54,.42,.12,.84)
box('Glass',0,.87,1.14,1.41,.93,.42,.12,.81)
box('Steel',0,.87,1.56,1.27,.9,.09)
box('Alloy',0,1.62,1.14,.77,.51,.08)
tube('Ink',0,-.83,.9,.76,.19)
box('Alloy',0,-.82,1.08,1.31,1.19,.51,.22,.75)
for s in sides:
    box('Team',s*.58,-.81,1.28,.26,1.11,.52)
    for j in sides:
        x=s*.32+j*.11
        link('Track',(x,-.81,1.52),(x,.25,2.58),.091)
        link('Steel',(x,.13,2.46),(x,.29,2.62),.104)
tube('Ink',-.61,-1.12,1.77,.073,.36)
link('Steel',(-.61,-1.12,2.1),(-.61,-.98,2.25),.114,3,12)['motion']=4
link('Track',(-.61,-1,2.25),(-.61,-.81,2.42),.032)['motion']=4

model('Lancer','Siege artillery')
tube('Track',0,0,.35,1.22,.61,.83,8)
box('Alloy',0,-.09,.84,2.04,2.92,.67,.42,.83)
for s in sides:
    for j in sides:
        x,y=s*1.52,j*1.53
        link('Track',(s*.61,j*.6,.71),(x,y,1.32),.31,1,6)
        link('Steel',(x,y,1.32),(x*1.29,y*1.26,.25),.26,.77,6)
        box('Team',x,y,1.11,.71,.76,.45,.12,.71)
        tube('Ink',x*1.29,y*1.26,.02,.4,.26,.63,6)
        box('Alloy',x*1.29,y*1.26,.05,.95,.24,.14)
    x=s*.69
    link('Light',(x,-1.66,1.73),(x,.1,1.73),.284)
    for j in range(6):
        y=-1.61+j*.31
        link('Steel',(x,y,1.73),(x,y+.083,1.73),.32)
    link('Team',(x,-1.71,1.73),(x,-1.46,1.73),.34)
    box('Team',s*.28,-.19,1.72,.23,2.43,.32)
    link('Steel',(s*.29,.51,1.68),(s*.29,2.42,1.96),.078)
link('Ink',(0,-1.65,1.61),(0,1.29,1.98),.36)
link('Alloy',(0,.81,1.92),(0,4.03,2.33),.255,.68)
link('Steel',(0,3.89,2.31),(0,4.49,2.4),.251)
link('Ink',(0,4.43,2.4),(0,4.53,2.42),.151)

def hull(x,y,w,d,z,sharp=True):
    back=-d*.51
    outline=[(-w*.39,back),(w*.39,back),(w*.5,-d*.28),(w*.46,d*.21),(0,d*.57),(-w*.46,d*.21),(-w*.5,-d*.28)]
    loft('Track',x,y,-.26,outline,[(0,.79),(.26+z*.66,1)])
    loft('Alloy',x,y,z*.66-.01,outline,[(0,1),(z*.34,.93)])
    loft('Steel' if sharp else 'Track',x,y,z,outline,[(0,.88),(.036,.88)])

def battery(x,y,z,s,direction=1,count=2):
    tube('Ink',x,y,z,.59*s,.13*s)
    box('Alloy',x,y,z+.12*s,1.1*s,1.1*s,.47*s,.25*s,.78)
    box('Team' if count==3 else 'Steel',x,y,z+.59*s,.84*s,.82*s,.06*s,.13*s)
    for j in range(count):
        u=x+s*(j-(count-1)/2)*.25
        link('Track',(u,y+.35*s*direction,z+.4*s),(u,y+1.56*s*direction,z+.49*s),.077*s)
        link('Steel',(u,y+1.31*s*direction,z+.47*s),(u,y+1.61*s*direction,z+.49*s),.093*s)

model('Cutter','Patrol gunboat')
hull(0,0,1.17,3.8,.48)
box('Track',0,-.11,.51,1,1.68,.42,.21,.73)
glass(0,.12,.91,.72,.89)
for s in sides:
    x=s*1.01
    fin('Alloy',s,0,0,.21,[(.33,.21),(1.19,-.13),(1.09,-.88),(.43,-.51)],.15)
    hull(x,-.19,.48,2.76,.36)
    box('Team',x,.04,.4,.39,1.37,.096)
    box('Light',x,-1.57,.04,.28,.09,.16)
    for j in range(3):box('Track',s*.268,-1.14-j*.21,.52,.36,.16,.21)
    fin('Team',s,0,0,.52,[(0,1.55),(.231,1.31),(.274,1.42),(0,1.72)],.026)
battery(0,.99,.51,.48,1,1)

model('Escort','AA cruiser')
hull(0,0,2.27,5.97,.72)
box('Alloy',0,-.21,.75,1.98,2.64,.72,.44,.83)
box('Glass',0,-.21,1.41,1.7,2.31,.16,.32)
box('Hull',0,-.21,1.57,1.66,2.18,.09,.35)
box('Alloy',0,-.26,1.66,1.58,1.68,1.47,.32,.48)
box('Light',0,-.26,3.13,.78,.81,.09,.16)
box('Steel',0,-.26,3.22,.77,.8,.79,.15,.26)
for s in sides:
    link('Team',(s*.68,-.72,1.7),(s*.33,-.49,3.12),.12,.57,5)
    box('Team',s*1.02,-.27,.44,.19,2.72,.29)
    for j in range(3):
        for i in range(2):
            box('Track',s*(.135+i*.24),1.26+j*.27,.75,.22,.24,.081,.03)
battery(0,2.13,.75,.49)
battery(0,-2.01,.75,.61,-1)

model('Manta','Stealth submarine')
outline=[(.83*math.cos(i*tau/24),2.47*math.sin(i*tau/24)) for i in range(24)]
loft('Ink',0,0,-.37,outline,[(0,.61),(.38,1),(.56,.96),(.74,.78),(.87,.48),(.91,.22)])
for s in sides:
    fin('Ink',s,0,0,-.09,[(.52,1.38),(1.05,.51),(2.37,-.19),(2.26,-.69),(1.69,-.61),(.52,-.68)],.27)
    fin('Team',s,0,0,.18,[(1.51,.17),(2.29,-.19),(2.19,-.31),(1.46,.074)],.021)
    fin('Track',s,0,0,.02,[(.31,-1.5),(.97,-2.38),(.26,-2.12)],.12)
    link('Light',(s*.42,1.41,.31),(s*.32,1.77,.29),.041)
    link('Track',(s*.24,1.38,.39),(s*.24,2.11,.23),.098)
box('Track',0,-.08,.44,.27,1.58,.41,.13,.53)
box('Team',0,-.12,.85,.091,.71,.025)
link('Ink',(0,-1.71,.11),(0,-2.31,.94),.2,.36,6)
link('Light',(0,-2.3,.01),(0,-2.49,.01),.18)

model('Atlas','Dreadnought')
for s in sides:
    hull(s*1.26,0,1.65,8.55,.96)
    box('Team',s*1.88,-.38,.57,.38,5.17,.45,.13)
    for j in range(7):
        y=-2.48+j*.67
        box('Track',s*1.72,y,1,.45,.6,.16)
        for m in range(3):box('Light',s*1.72,y+.13-m*.13,1.16,.31,.061,.025)
    for j in [-2.81,-1.67,-.45,.74,1.93]:battery(s*1.29,j,1.11,.49,1)
    for y in (2.4,2.9):box('Team',s*1.23,y,1,.94,.22,.08)
box('Track',0,-.18,.53,3.18,7.21,.52,.51)
box('Steel',0,-.12,1.04,2.11,6.92,.19,.32)
for y,z,d in [(2.55,1.21,1),(.96,1.92,1),(-2.64,1.21,-1)]:
    tube('Alloy',0,y,1.21,.84,z-1.19)
    battery(0,y,z,1.36,d,3)
for i in range(3):
    w=2.23-i*.53
    z=1.21+i*.69
    box('Alloy',0,-.79,z,w,w*.86,.55,.29,.85)
    box('Glass',0,-.79,z+.54,w*.89,w*.79,.16,.28)
    box('Hull',0,-.79,z+.7,w*.94,w*.81,.086,.26)
tube('Track',0,-.82,3.36,.31,.82,.51)
box('Team',0,-.82,4.14,1.32,.24,.22)
tube('Ink',0,-.82,4.36,.059,.51)

model('Kite','Interceptor')
loft('Alloy',0,0,.1,[(-.32,-1.46),(.32,-1.46),(.37,.34),(0,2.05),(-.37,.34)],[(0,.81),(.12,1),(.31,.83)])
glass(0,.47,.39,.39,1.22)
fin('Team',1,0,0,.41,[(-.16,1.04),(0,1.74),(.16,1.04)],.027)
for s in sides:
    fin('Steel',s,0,0,.19,[(.23,-.21),(.71,-.04),(1.82,.99),(1.88,.61),(.71,-.83),(.2,-1.11)],.106)
    fin('Team',s,0,0,.301,[(.67,-.042),(1.81,.99),(1.81,.73),(.66,-.25)],.037)
    fin('Alloy',s,0,0,.23,[(.14,1.23),(.77,.67),(.16,.69)],.077)
    fin('Track',s,0,0,.2,[(.19,-.56),(.94,-1.36),(.24,-1.31)],.091)
    link('Track',(s*.25,.04,.39),(s*.25,-1.41,.39),.18)
    link('Light',(s*.25,-1.41,.39),(s*.25,-1.53,.39),.129)
    link('Alloy',(s*.34,-.76,.39),(s*.65,-1.28,1),.16,.33,5)

model('Ferry','Assault dropship')
box('Alloy',0,1.47,.24,1.51,2.51,.81,.47,.73)
glass(0,1.98,1.04,.98,1.38)
box('Ink',0,2.61,.52,.8,.21,.16)
box('Steel',0,.78,.84,5.94,1.21,.29,.25)
box('Track',0,-2.39,.85,3.02,.57,.24)
for s in sides:
    box('Track',s*1.14,-.61,.64,.54,4.32,.56,.19,.82)
    box('Team',s*1.14,-1.31,1.19,.38,1.51,.071)
    link('Alloy',(s*1.13,-2.06,1.09),(s*1.19,-2.68,1.87),.24,.4,5)
    box('Alloy',s*.67,-.22,.48,.21,2.21,.23)
    for j in sides:
        box('Ink',s*.68,.71*j,-.21,.12,.17,.94)
        box('Steel',s*.59,.71*j,-.22,.36,.29,.12)
    for off in [1.68,2.83]:
        x=s*off
        box('Ink',x,.62,.51,.79,2.21,.86,.26)
        box('Steel',x,.72,1.28,.73,1.84,.18,.22)
        box('Team',x,1.19,.57,.85,1.08,.91,.23,.88)
        box('Track',x,1.72,.77,.57,.076,.49)
        tube('Light',x,1.21,.42,.29,.14)
        ribs(x,.41,1.46,.45,5)

model('Gale','Strike gunship')
box('Track',0,-.06,.18,1.08,3.61,.65,.48,.71)
box('Alloy',0,-.19,.78,.85,3.12,.26,.27,.77)
glass(0,1.02,.86,.77,1.26)
link('Track',(0,1.51,.32),(0,2.21,.26),.124)
box('Steel',0,-1.61,.53,2.09,.44,.18)
for s in sides:
    box('Team',s*.88,-1.66,.57,.154,.65,.71,.07,.82)
    box('Alloy',s*.73,.28,.41,1.13,1.04,.32)
    link('Track',(s*.61,-.41,.29),(s*.61,1.19,.29),.166)
    x=s*1.71
    tube('Ink',x,.36,.29,.83,.38,1,20)
    tube('Team',x,.36,.66,.81,.14,.98,20)
    tube('Ink',x,.36,.796,.666,.013,1,20)
    for i in range(11):
        a=i*tau/11
        fin('Steel',1,x,.36,.814,[(.16*cos(a),.16*sin(a)),(.65*cos(a+.32),.65*sin(a+.32)),(.64*cos(a+.63),.64*sin(a+.63)),(.13*cos(a+.32),.13*sin(a+.32))],.031)
    tube('Alloy',x,.36,.83,.21,.13,.69)
    box('Alloy',s*2.54,.34,.27,.41,1.28,.47)
    box('Ink',s*2.54,.97,.34,.33,.08,.31)

model('Tempest','Heavy bomber')
for s in sides:
    wing=[(0,2.23),(3.96,-1.49),(3.77,-1.87),(2.31,-.97),(1.78,-1.49),(1.12,-.76),(.68,-1.3),(0,-.91)]
    fin('Ink',s,0,0,.19,wing,.23)
    fin('Alloy',s,0,0,.41,wing,.14)
    fin('Team',s,0,0,.55,[(0,1.83),(3.78,-1.52),(3.55,-1.62),(0,1.48)],.027)
    fin('Steel',s,0,0,.56,[(.16,1.2),(1.84,-.48),(.23,-.78)],.051)
    for x in [.55,.99]:
        box('Track',s*x,-.24,.57,.38,1.35,.25,.12,.81)
        box('Light',s*x,-.91,.61,.27,.12,.09)
        ribs(s*x,-.26,.82,.21,4)
    for i in range(5):
        box('Light',s*.27,.71-.27*i,.11,.54,.16,.1)
box('Track',0,.47,.51,.91,2.15,.21,.37,.74)
glass(0,1.11,.71,.71,.89)

def pad(w,d):
    box('Ink',0,0,-.46,w,d,.80,.46,.93)
    box('Steel',0,0,.34,w*.96,d*.96,.16,.4)
    box('Track',0,0,.5,w*.85,d*.85,.05,.34)
    for s in sides:
        for j in sides:
            box('Team',s*w*.37,j*d*.43,.48,w*.145,.34,.12)
def tower(x,y,z,w,h):
    box('Hull',x,y,z,w,w,h*.57,w*.16,.89)
    box('Glass',x,y,z+h*.57,w*.88,w*.88,h*.22,w*.1,.83)
    box('Team',x,y,z+h*.79,w*.96,w*.96,h*.21,w*.14,.86)
    box('Light',x,y-w*.415,z+h*.64,w*.67,.09,h*.06)

model('Citadel','Command mech')
for s in sides:
    x=s*.79
    box('Ink',x,.09,.02,1.11,1.69,.29,.28)
    box('Alloy',x,.13,.29,1.09,1.61,.32,.27,.75)
    for j in sides: box('Steel',x+j*.27,.86,.12,.38,.52,.26,.1,.7)
    link('Track',(x,-.22,.49),(x,.19,1.41),.43)
    box('Alloy',x,-.15,.6,.89,.91,.88,.19,1.14)
    box('Team',x,.41,1.1,.76,.34,.51,.11)
    link('Ink',(x-.53,.11,1.35),(x+.53,.11,1.35),.33)
    link('Steel',(x+s*.52,.11,1.35),(x+s*.59,.11,1.35),.22)
    link('Track',(x,.08,1.47),(x*.81,-.17,2.32),.4)
    box('Alloy',x*.93,-.1,1.56,.87,.86,.71,.15,.95)
    box('Steel',x*.91,.31,1.68,.64,.12,.45)
tube('Ink',0,0,1.96,.97,.71,1.24,8)
tube('Steel',0,0,2.29,1.09,.16,1.06,8)
box('Track',0,0,2.56,2.35,1.69,.84,.32,1.13)
box('Alloy',0,0,3.29,2.69,1.94,1.09,.42,.85)
box('Team',0,.91,2.96,1.61,.23,.37,.1)
box('Track',0,0,4.32,1.18,1.69,.16,.23)
for d in sides:
    y=.98*d
    link('Ink',(0,d*.78,3.74),(0,y*1.16,3.74),.61,.85,6)
    link('Team',(0,y*1.16,3.74),(0,y*1.24,3.74),.466,.95,6)
    link('Light',(0,y*1.24,3.74),(0,y*1.31,3.74),.34,.83,6)
tube('Team',0,0,4.48,.52,.11)
tube('Light',0,0,4.59,.37,.08)
tube('Glass',0,0,4.67,.19,.03)
for s in sides:
    ribs(s*.82,.33,4.38,.35,7)
    box('Track',s*.91,-.54,4.25,.25,.27,.72)
    tube('Ink',s*.91,-.54,4.95,.042,.64)
    link('Ink',(s*1.07,0,3.64),(s*2,0,3.64),.65)
    box('Ink',s*1.92,-.03,3.22,1.38,1.69,.83,.33,.98)
    box('Team',s*1.92,-.03,3.33,1.42,1.8,1.04,.37,.87)
    box('Steel',s*1.92,-.03,4.37,1.25,1.59,.11,.3)
    box('Team',s*1.92,-.03,4.48,1.16,1.5,.09,.25)
    for j in sides:
        link('Track',(s*1.92+j*.21,-.11,4.55),(s*1.92+j*.21,-.38,5.23),.127,.39,5)
    for i in range(6):
        box('Gold',s*1.45,-.58+i*.21,4.57,.127,.111,.031)
    box('Track',s*1.99,-.04,2.12,.84,.91,1.31,.22)
    link('Ink',(s*1.52,.02,2.46),(s*2.42,.02,2.46),.44)
    link('Steel',(s*2.42,.02,2.46),(s*2.5,.02,2.46),.29)
    box('Alloy',s*2,.64,2.09,.95,1.12,.82,.19)
    box('Team',s*2,.64,2.91,.84,.84,.12,.12)
for z in (2.28,2.68):
    link('Ink',(2,1,z),(2,2.41,z),.246)
    link('Light',(2,1.29,z),(2,2,z),.25)
    link('Steel',(2,2.01,z),(2,2.36,z),.261)
    link('Ink',(2,2.36,z),(2,2.49,z),.154)
link('Track',(-2,1,2.49),(-2,1.77,2.49),.54,.86)
link('Team',(-2,1.77,2.49),(-2,1.83,2.49),.42)
link('Light',(-2,1.83,2.49),(-2,1.93,2.49),.34,.68)
for i in range(3):
    u,v=cos(i*tau/3+.51),sin(i*tau/3+.51)
    a=(-2+u*.56,1.96,2.49+v*.56)
    link('Steel',(-2+u*.37,1.49,2.49+v*.37),a,.14)
    link('Ink',a,(-2+u*.31,2.32,2.49+v*.31),.15,.38)

recipes = Path(__file__).with_name('infrastructure.py')
exec(compile(recipes.read_text(encoding='utf8'),str(recipes),'exec'))

model('Engineer','Hover engineer')
box('Ink',0,-.51,.08,2.12,1.28,.32,.27)
box('Alloy',0,-.49,.36,1.95,1.17,.53,.22,.89)
box('Track',0,-.28,.43,1.17,.91,.63,.22,.87)
box('Steel',0,-.28,1.04,1.05,.81,.055,.17)
glass(0,-.12,1.04,.86,.63)
tube('Ink',0,-.82,.93,.42,.12)
tube('Alloy',0,-.82,1.04,.395,.28)
tube('Steel',0,-.82,1.32,.29,.05)
tube('Track',0,-.82,1.37,.15,.04)
for s in sides:
    x=s*.85
    box('Ink',x,.22,.09,.73,2.82,.36,.28)
    box('Track',x,.22,.42,.68,2.71,.16,.22)
    box('Alloy',x,.21,.56,.64,2.63,.32,.18,.87)
    box('Team',s*1.11,.22,.68,.1,2.23,.2)
    box('Team',x,.87,.88,.53,.28,.049)
    box('Steel',x,1.23,.884,.49,.38,.033)
    ribs(x,-.33,.883,.32,6)
    for j in [-.75,-.32,.15,.6,1.1]:
        box('Light',s*1.21,j,.21,.042,.25,.1)
    for j in range(4):
        box('Gold',s*.608,.12+j*.127,.89,.081,.072,.035)
    a,bp,c=(s*.47,.19,.76),(s*.29,.71,.55),(s*.29,1.15,.33)
    link('Ink',a,bp,.124)
    link('Steel',bp,c,.11,.73)
    link('Ink',(s*.15,.71,.55),(s*.46,.71,.55),.151)
    link('Gold',(s*.14,.71,.55),(s*.22,.71,.55),.085)
    link('Team',c,(s*.29,1.35,.27),.109,.66)
    link('Light',(s*.29,1.35,.27),(s*.29,1.56,.22),.073,.21)

model('Float','Offshore pontoons')
buoy(3.72,3.71)
model('Relay','Relay')
tube('Ink',0,0,-.25,1.74,.66,n=6)
tube('Hull',0,0,.41,1.5,.34,n=6)
tube('Team',0,0,.75,1.23,.27,n=6)
for s in sides:
    box('Track',s*.63,0,.87,.44,.44,2.09)
    box('Team',s*.63,0,2.96,.43,.43,.46)
tube('Light',0,0,.98,.15,2.82)
model('Fir','Fir')
tube('Bark',0,0,-.12,.14,1)
for i,m in enumerate(['Pine','Leaf','Tip']):
    tube(m,0,0,.36+i*.54,.85-i*.14,1.29,.012,7)
model('Granite','Granite')
tube('Stone',0,0,-.26,.99,1.03,.73,7)
tube('Cap',0,0,.77,.71,.26,.64,7)
tube('Stone',.5,-.51,-.16,.53,.72,.41,5)
model('Seam','Ore seam')
for x,y,r,h in [(-.53,.26,.65,.83),(.61,.4,.56,.58),(.06,-.38,.6,1.11)]:
    tube('Stone',x,y,-.21,r*1.18,.56,.81,5)
    tube('Ore',x,y,.31,r*.78,h,.61,5)
model('Grass','Scrub')
for s in sides:
    tube('Tip',s*.28,.06,-.09,.43,.41,.47,6)
tube('Leaf',0,-.14,.01,.46,.59,.26,6)

model('Leviathan','Amphibious Leviathan')
box('Ink',0,0,.33,13.65,21.8,1.81,1.45)
box('Alloy',0,0,2,14,21.5,1.27,1.67,.94)
box('Track',0,.21,3.24,12.94,20.56,.43,1.25)
for s in sides:
    for j in [-8,-3,2,7]:
        box('Ink',s*6.43,j,.03,2.31,4.4,1.82,.61)
        box('Team',s*6.74,j,1.61,2.15,4.54,1.21,.6,.76)
        box('Alloy',s*6.64,j,2.82,1.84,4,.31,.24)
        box('Light',s*7.58,j,.89,.24,3.36,.4)
        for i in range(3):
            link('Track',(s*6.91,j-1.31+1.28*i,.69),(s*7.64,j-1.31+1.28*i,.69),.64)
    box('Light',s*2.38,10.85,.81,1.41,.35,.87)
    for j in range(7):
        box('Alloy',s*6.1,-8.52+2.56*j,3.62,1.15,2.22,.27)
        if s==1:battery(s*6.1,-8.52+2.56*j,3.87,.92)
# Port flight deck, rotated as one local frame.
def deck(m,x,y,w,d,z,h):
    a=-.125
    piece=box(m,-3.94+x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z,w,d,h,min(.41,w*.08))
    pivot=Vector((-3.94+x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z))
    for vert in piece.data.vertices:vert.co-=pivot
    piece.location=pivot
    piece.rotation_euler.z=a
deck('Steel',0,0,4.45,24,3.61,.52)
deck('Track',0,0,4.18,23.64,4.13,.061)
for s in sides:
    deck('Hull',s*1.79,0,.12,22.9,4.19,.043)
    for j in range(12):
        deck('Team',s*1.48,j*1.89-10.5,.32,1.09,4.2,.039)
for j in range(19):deck('Hull',0,-10.62+1.15*j,.13,.63,4.19,.05)
for j in (2,3,4,-8,-7,-6):
    for s in sides:fin('Team',s,-3.94+j*.125,j,4.25,[(0,.58),(1.25,-.17),(1.25,-.59),(0,.19)],.067)
for i in range(4):
    z=3.65+i*1.21
    w,d=5.11-i*.91,9.91-i*1.79
    box('Alloy',.58,-2.32,z,w,d,.93,.68,.88)
    box('Glass',.58,-2.32,z+.91,w*.9,d*.9,.25,.46)
    box('Steel',.58,-2.32,z+1.16,w*.95,d*.94,.14,.46)
for y in (-4.38,-2.41,-.41):
    tube('Ink',.59,y,8.41,.72,1.51,.61,8)
    tube('Team',.59,y,9.92,.51,.34)
    tube('Steel',.59,y,10.25,.11,1.45,.36)
for j in range(3):battery(.31,3.77+j*2.21,3.66+(.31 if j==0 else 0),1.64,1,3)
for j in [-8.68,-6.85]:
    for x in [-.7,1.1,3.7]:battery(x,j,3.67,1.31,-1)
box('Ink',4.19,-.61,3.65,3.07,9.31,2.35,.58)
box('Team',4.19,-.62,5.88,2.76,8.98,.63,.44)
link('Alloy',(4.19,-1.91,6.3),(4.19,4.85,6.57),1.41,.81,12)
for y in range(-1,5):
    link('Steel',(4.19,y,6.41),(4.19,y+.31,6.41),1.45-.05*y)
for s in sides:
    box('Alloy',4.19+s*.55,8.93,5.95,.91,10.72,1.39,.25)
    box('Team',4.19+s*.55,9.05,7.33,.78,5.89,.11)
box('Light',4.19,9.29,6.67,.22,10,.24)
box('Track',4.19,14.11,5.76,2.05,1.13,1.72,.29)


if len(sys.argv)>sys.argv.index('--')+2:
    refs=b.data.collections.new('07   Concepts  |  toggle viewport')
    scene.collection.children.link(refs)
    paths=Path(sys.argv[sys.argv.index('--')+2]).read_text('utf-8-sig').splitlines()
    keys='Citadel Engineer Skimmer Bison Truck Lancer Cutter Escort Manta Atlas Kite Ferry Gale Tempest Leviathan Structures'.split()
    if len(paths)!=len(keys):raise ValueError('Expected the 16 references in roster order')
    for i,(tag,path) in enumerate(zip(keys,paths)):
        image=b.data.images.load(path)
        image.name=tag+'  |  supplied concept'
        image.pack()
        image.filepath_raw='//references/'+tag+'.png'
        obj=b.data.objects.new(tag+'  |  reference',None)
        refs.objects.link(obj)
        obj.empty_display_type='IMAGE'
        obj.data=image
        obj.empty_display_size=7.5
        obj.location=(-27+9*(i%8),35-9*(i//8),0)
        obj.empty_image_depth='FRONT'
        obj.hide_render=True
    refs.hide_viewport=True
b.context.view_layer.update()
for screen in b.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.shading.type='SOLID'
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
            space.shading.cavity_type='BOTH'
            space.shading.show_shadows=True
            view=space.region_3d
            view.view_location=(8,-2,0)
            view.view_rotation=Vector((-.16,.54,-1)).to_track_quat('-Z','Y')
            view.view_distance=69
            view.view_perspective='ORTHO'
scene['guide']='X across, +Y nose, Z up. Keep asset_id on parents. Team material follows the player.'
b.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
