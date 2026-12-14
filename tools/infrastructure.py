"""Model recipes run inside the library builder. Each variant is a separate editable group."""
def around(radius,count,offset=0):
    for i in range(count):
        a=tau*i/count+offset
        yield radius*cos(a),radius*sin(a),a

def arc(m,x,y,z,ri,ro,h,n=12):
    for i in range(n):
        a,beta=tau*i/n,tau*(i+1)/n
        poly=[(r*cos(t),r*sin(t)) for r,t in [(ri,a),(ro,a),(ro,beta),(ri,beta)]]
        loft(m,x,y,z,poly,[(0,1),(h,1)])

def base(r,n=8):
    tube('Track',0,0,-.44,r,.91,.89,n)
    tube('Steel',0,0,.47,r*.91,.14,.91,n)
    tube('Alloy',0,0,.61,r*.77,.055,1,n)

def buoy(w,d,rig=False):
    z=.72 if rig else .31
    for s in sides:
        x=s*w*.38
        box('Ink',x,0,-.34,w*.32,d,.58,.26)
        box('Alloy',x,0,.17,w*.31,d,.25,.17)
        box('Team',x,0,.42,w*.21,d*.58,.09)
        for j in sides:
            y=j*d*.38
            tube('Track',x,y,-1.26 if rig else -.45,.29,2.1 if rig else 1.02,1)
            tube('Steel',x,y,z,.26,.21)
            tube('Amber',x,y,z+.21,.13,.15)
    box('Steel',0,0,z-.17,w*.95,d*.94,.19,.28)
    box('Track',0,0,z, w*.86,d*.87,.055,.27)

def mine(wet):
    if wet:
        buoy(3.8,3.9,True)
        tube('Plasma',0,0,-1.25,.33,2)
    else:base(1.74,6)
    tube('Ink',0,0,.61,.78,.24)
    tube('Amber',0,0,.85,.55,.061)
    tube('Steel',0,0,.93,.17,1.96)
    tube('Alloy',0,0,1.43,.31,.67)['motion']=3
    for z in (1.43,1.62,1.97):
        tube('Track',0,0,z,.36,.07,1)['motion']=3
    for s in sides:
        tube('Steel',s*1.22,.44,.56,.22,.97)
        tube('Ink',s*1.22,.44,1.53,.19,.1)
        link('Amber',(s*1.22,.44,1.57),(s*.7,.44,1.57),.061)
    tube('Team',0,0,2.77,.63,.26)
    tube('Hull',0,0,3.03,.44,.16)
    for x,y,_ in around(1.37,3,-1.57):
        link('Alloy',(x,y,.52),(.26*x,.26*y,2.87),.26,.64,6)
        link('Team',(.68*x,.68*y,1.58),(.56*x,.56*y,1.93),.27,.9,6)
        link('Amber',(x,y,.69),(0,0,.73),.081)
        tube('Track',x,y,.41,.36,.47,.77,6)

def sensor(wet):
    if wet:
        buoy(3,3)
        arc('Team',0,0,.31,1.42,1.67,.28,12)
    base(1.51)
    tube('Team',0,0,.65,1.07,.41,.81,8)
    tube('Ink',0,0,1.06,.71,1.98,.36,8)
    for x,y,_ in around(.63,4,.78):link('Steel',(x,y,1),(.51*x,.51*y,2.93),.096)
    tube('Alloy',0,0,3,.49,.24)
    for s in sides:
        fin('Alloy',s,0,0,3.19,[(0,.24),(1.25,.127),(1.96,-.37),(1.84,-.54),(0,-.18)],.58)['motion']=1
        link('Plasma',(0,.24,3.48),(s*1.25,.127,3.48),.075)['motion']=1
        box('Team',s*1.86,-.37,3.12,.33,.47,.75)['motion']=1

def depot(wet):
    if wet:buoy(4.21,4.08)
    base(2.19,6)
    arc('Team',0,0,.68,1.62,1.91,.1,6)
    for s in [-1,0,1]:
        box('Track',s*.59,0,.67,.45,1.94,.05)
        for j in range(6):box('Plasma',s*.59,.72-.28*j,.72,.32,.082,.041)
    for x,y,_ in around(1.72,3):
        tube('Alloy',x,y,.73,.29,.32)
        link('Steel',(x,y,.93),(1.1*x,1.1*y,1.64),.131)
        link('Ink',(1.1*x,1.1*y,1.64),(.69*x,.69*y,1.86),.116)
        link('Hull',(.69*x,.69*y,1.86),(.51*x,.51*y,1.19),.12,.36)
        tube('Light',x*.51,y*.51,1.14,.078,.12)

def flak(wet):
    if wet:buoy(3.33,3.26)
    pad(2.94,2.94)
    tube('Alloy',0,0,.51,1.18,.55,.81,8)
    box('Track',0,0,1,.99,1.19,.84)
    for s in sides:
        box('Team',s*.59,0,1.11,.38,1.17,.81)
        box('Ink',s*.91,-.27,1.07,.31,.67,.56)
        for j in sides:
            x=s*.37+j*.15
            link('Alloy',(x,0,1.64),(x,1.12,2.76),.132)
            link('Ink',(x,.95,2.59),(x,1.16,2.8),.15)
            link('Steel',(x,.57,2.21),(x,.71,2.35),.155)
            tube('Amber',s*.91,-.27+j*.16,1.63,.087,.095)

model('Extractor','Extractor')
mine(False)
model('Reactor','Power reactor')
base(1.72)
tube('Track',0,0,.5,1.27,.54)
tube('Plasma',0,0,1.04,.89,2.21,1,16)
for z in [1.12,3.12]:
    tube('Alloy',0,0,z,1.16,.24)
    tube('Steel',0,0,z+.23,1.03,.14)
tube('Plasma',0,0,3.51,.82,.13)
tube('Light',0,0,3.64,.44,.14)
for x,y,_ in around(.94,8):
    tube('Alloy',x,y,1.29,.068,1.87,1,6)
    tube('Track',x,y,3.47,.113,.14,1,6)
for x,y,a in around(1.71,4,math.pi/4):
    for m,offset,r in [('Ink',0,.53),('Team',.24,.35)]:
        link(m,(x,y,.1+offset),(.54*x,.54*y,2.43+offset),r,.66,5)
    link('Team',(1.22*x,1.22*y,.52),(.64*x,.64*y,2.79),.135,.87,5)
    for j in range(4):
        link('Amber' if j%2 else 'Ink',(x*.8,y*.8,1.01+j*.17),(x*.9,y*.9,1.21+j*.17),.29,.9,5)

model('Foundry','Land factory')
pad(6,5.54)
for s in sides:
    x=s*2.23
    box('Track',x,0,.48,1.7,5.28,1.83,.32,.77)
    box('Steel',x,0,2.31,1.34,4.11,.28)
    box('Team',x,.02,2.59,1.26,3,.19)
    box('Alloy',x,-1.43,.76,1.73,.51,1.61)
    for j in range(6):box('Amber' if j%2 else 'Ink',s*1.29,-1.48-j*.235,.55,.16,.23,.06)
    for j in [-1,1]:
        box('Ink',s*2.23,j*1.78,2.59,.77,.53,.074)
        for k in range(3):box('Steel',s*2.23,j*1.78+.14*(k-1),2.67,.68,.057,.033)
    for j in range(4):
        box('Alloy',s*2.97,-1.99+1.27*j,.23,.38,.42,1.7,.068,.71)
    box('Plasma',s*2.21,-2.62,1.64,.87,.17,.115)
    box('Alloy',s*2.21,-2.5,1.73,.99,.32,.12)
    tube('Amber',s*.7,.12,1.83,.14,.13)
    link('Alloy',(s*1.46,.22,2.86),(s*.72,.1,1.89),.16)
    link('Plasma',(s*.72,.1,1.89),(s*.54,.1,1.46),.16,.35)
box('Team',0,.22,2.79,5.31,.34,.36)
box('Alloy',0,1.96,.5,3.66,1.16,2.04)
box('Glass',0,1.33,1.06,2.94,.21,1.16)
ramp=[(x,y,z) for z0 in [-.09,0] for x,y,z in [(-1.36,-2.7,.56+z0),(1.36,-2.7,.56+z0),(1.36,-3.54,.05+z0),(-1.36,-3.54,.05+z0)]]
mesh('Steel',ramp,[(0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)])
for j in range(3):crest(0,-1.35-j*.47,.555,1.31)

model('Dock','Naval yard')
for s in sides:
    x=2.57*s
    box('Ink',x,0,-.63,1.61,7.71,1.21,.33)
    box('Steel',x,0,.57,1.59,7.63,.33)
    box('Team',x,0,.9,1.17,6.71,.15)
    for j in sides:
        tube('Amber',x,j*3.54,.9,.17,.33)
        y=1.86*j
        for off in sides:box('Alloy',x+off*.29,y,1,.16,.57,2.81)
        for k in range(4):
            a=x+(-1)**k*.29
            link('Steel',(a,y,1.09+k*.63),(2*x-a,y,1.72+k*.63),.068)
        box('Plasma',s*1.8,y,.34,.12,2.41,.14)
for j in sides:
    box('Team',0,1.86*j,3.79,6.87,.61,.37)
    box('Track',0,1.86*j,4.15,6.17,.26,.17)
    for x in [-2.6,-1.4,1.4,2.6]:box('Steel',x,1.86*j,4.11,.23,.63,.21)
    box('Plasma',0,1.86*j,3.38,.71,.51,.39)
box('Alloy',0,3.19,.17,4.75,1.31,.79)

model('Airfield','Airfield')
pad(6.73,4.92)
box('Ink',0,-.92,.54,6.68,2.36,.14)
for s in sides:
    box('Team',0,-.92+s*1.04,.68,6.48,.16,.05)
    for j in range(8):box('Plasma',-2.81+.8*j,-.92+s*.27,.68,.58,.071,.06)
for s in sides:
    for j in range(5):box('Hull',s*2.91,-1.59+j*.33,.688,.43,.14,.035)
tower(2.24,1.21,.51,1.47,2.9)
tube('Steel',2.24,1.21,3.41,.089,.91)
box('Alloy',-.94,1.28,.53,3.73,1.84,1.29,.32,.82)
box('Team',-.94,1.28,1.82,2.95,1.47,.16)
box('Track',-.94,.33,.62,2.83,.36,.85)
for j in range(3):box('Steel',-.94,.123,.79+.19*j,2.72,.1,.038)
box('Plasma',-.94,.18,1.42,2.63,.081,.074)

model('Core','Tech core')
arc('Track',0,0,-.35,1.54,2.88,1.02,6)
arc('Team',0,0,.67,1.71,2.71,.21,6)
tube('Plasma',0,0,.16,.96,.21)
for x,y,_ in around(2.14,3):
    for r,z,rr,zz in [(1,.77,1.06,2),(1.06,2,.89,3.29),(.89,3.29,.58,4)]:
        link('Steel',(x*r,y*r,z),(x*rr,y*rr,zz),.33,.71,6)
        link('Team',(x*r*.9,y*r*.9,z),(x*rr*.9,y*rr*.9,zz),.23,.77,6)
loft('Plasma',0,0,1.6,[(x,y) for x,y,_ in around(1.07,6)],[(0,.025),(1.18,1),(2.71,.025)])['motion']=2
arc('Hull',0,0,2.71,1.1,1.22,.15,8)
for x,y,_ in around(2.33,6):tube('Steel',x,y,.88,.29,.16,.8,6)
model('Array','Radar and sonar')
sensor(False)
model('Veil','Jammer')
base(1.84,3)
for j in range(4):
    r=1.94-j*.42
    tube('Ink',0,0,.53+j*.79,r,.76,max(.09,(r-.53)/r),3)
    tube('Team',0,0,1.29+j*.79,max(.13,r-.66),.057,.9,3)
    for x,y,_ in around(r,3):link('Team',(x,y,.56+j*.79),(x*.48,y*.48,1.23+j*.79),.051,.57,5)
model('Depot','Forward depot')
depot(False)
model('Guard','Light turret')
base(1.32)
tube('Alloy',0,0,.51,1.13,.37,.76)
battery(0,0,.87,1.19)
box('Team',0,0,1.65,.91,.87,.066)
model('Flak','Flak battery')
flak(False)

model('Anchor','HQ citadel')
base(3.62,8)
tube('Team',0,0,.62,3.07,.36,.94,8)
tube('Alloy',0,0,.95,2.89,1.18,.81,8)
tube('Track',0,0,2.13,2.19,.21,.97,8)
tube('Steel',0,0,2.34,1.81,.73,.76,8)
tube('Glass',0,0,3.07,1.41,.38,.95,8)
tube('Team',0,0,3.45,1.49,.21,.93,8)
tube('Hull',0,0,3.66,1.43,.21,.91,8)
for x,y,_ in around(2.93,8):
    link('Steel',(x*1.11,y*1.11,.04),(x*.71,y*.71,2.19),.51,.72,6)
    box('Team',x*.74,y*.74,2.15,.61,.64,.18)
for i in [-1,0,1]:
    tube('Track',i*.57,0,3.84,.17,1.71-abs(i)*.73,.37)
    tube('Plasma',i*.57,0,5.53-abs(i)*.73,.086,.16)
for s in sides:
    box('Ink',s*2.04,-1.7,.42,1.53,1.56,1.31)
    box('Steel',s*2.04,-1.7,1.73,1.6,1.51,.24)
    box('Plasma',s*2.04,-2.51,1.37,1.14,.12,.1)
    for i in range(4):box('Hull',s*2.04,-2.51,.55+.18*i,1.12,.1,.049)
    tube('Alloy',s*1.1,-.06,3.81,.21,.27,.84,8)
box('Track',0,-2.83,.42,1.37,.59,1.54)
box('Ink',0,-3.17,.48,1.08,.21,1.23)
for j in range(5):box('Alloy',0,-3.28,.6+j*.19,1,.07,.14)
box('Plasma',0,-3.24,1.67,.91,.14,.11)
model('Rig','Offshore rig')
mine(True)
model('Sonar','Sonar buoy')
sensor(True)
model('Drydock','Floating depot')
depot(True)
model('Buoy','Torpedo buoy')
buoy(2.42,2.44)
tube('Team',0,0,.4,1.48,.59,.78,6)
tube('Alloy',0,0,.99,.96,.21)
tube('Glass',0,0,1.2,.57,.39,.54)
tube('Plasma',0,0,1.59,.31,.08)
for x,y,_ in around(1.33,4):
    link('Plasma',(x*.45,y*.45,-.28),(x,y,.09),.191)
model('Barge','Flak barge')
flak(True)
