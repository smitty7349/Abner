// The simulation's odd-row layout has a fixed 96-column stride, even for small worlds.
const DX = Math.sqrt(3), DY = 1.5, STEP = Math.PI / 3, STRIDE = 96
const clamp = (n, lo, hi) => Math.max(lo, Math.min(hi, n))
const corners = Array.from({length:6}, (_,k) => [Math.sin(k*STEP), -Math.cos(k*STEP)])
const edges = r=>corners.map(([x,y],d)=>[x*r,y*r,corners[(d+1)%6][0]*r,corners[(d+1)%6][1]*r])
const coasts=edges(50), borders=edges(48)
const roads=corners.map((_,d)=>[0,0,Math.sin(d*STEP+STEP/2)*44,-Math.cos(d*STEP+STEP/2)*44])
export const colors = ['#54e4dd','#ffbf57','#ff7868','#b6a4ff']
export const nations = ['Tideborn','Verdant','Dominion','Meridian']
export const terrain = ['Grassland','Forest','Highlands','Dunes','Coast','Tundra','Ocean']
export const goods = ['','Grain','Iron','Relics','Rare earths','Gold','Oasis']
export const works = ['','Farm','Mine','Sawmill','Road','Fishery','Trading post','Solar farm']
export const troops = ['Infantry','Scout','Archer','Tank','Artillery','Spearman','Cavalry','Shield guard',
    'Battering ram','Marine','Combat engineer','Rifleman','Anti-tank gun','Mobile flak','Armored car',
    'Supply column','Airborne infantry','Rocket battery','Mobile radar','Siege walker','Worker','Settler']
const ink = '#182d30', cream = '#fff5cf'
const ground = [
  ['#b9cf80','#88b268'], ['#80ad68','#4a8d61'], ['#bdbea1','#969f81'],
  ['#f5db94','#e0b36d'], ['#f7da99','#c7bc86'], ['#ecf1e4','#b6d4ce'], ['#359cb2','#155176']
]

function path(g,points,fill,stroke,width=1) {
  g.beginPath()
  for(let i=0;i<points.length;i+=2)g.lineTo(points[i],points[i+1])
  if(fill){g.closePath();g.fillStyle=fill;g.fill()}
  if(stroke){g.lineWidth=width;g.strokeStyle=stroke;g.stroke()}
}
const line = (g,points,color,width) => path(g,points,null,color,width)
function dot(g,x,y,rx,ry,color,border,width=1) {
  g.beginPath()
  g.ellipse(x,y,rx,ry,0,0,Math.PI*2)
  g.fillStyle=color;g.fill()
  if(border){g.strokeStyle=border;g.lineWidth=width;g.stroke()}
}
function seed(i){
  let s=(i*50621+3907)>>>0
  return () => ((s=(Math.imul(1664525,s)+1013904223)>>>0)/4294967296)
}
function hex(g, r){
  g.beginPath()
  for(const [x,y] of corners)g.lineTo(x*r,y*r)
  g.closePath()
}
function pine(g,x,y,r,snow=false) {
  g.save();g.translate(x,y);g.scale(r,r)
  dot(g,3,0,6.5,2.5,'#173b383e')
  line(g,[0,0,0,-6],'#76552c',1.8)
  path(g,[-6,-2,-3,-9,-4,-9,0,-19,5,-9,3,-9,6,-3,0,-1],snow?'#608a85':'#245e4e')
  path(g,[-6,-2,-3,-9,-4,-9,0,-19,0,-4],snow?'#9ac3b1':'#489261')
  path(g,[-4,-9,0,-19,4,-9,0,-11],snow?'#fff7ea':'#8fb358')
  g.restore()
}
function peak(g,x,y,s) {
  g.save();g.translate(x,y);g.scale(s,s)
  path(g,[-26,0,0,-33,30,3,4,9], '#5b6c60')
  path(g,[-26,0,0,-33,-9,-10,-1,-13,-6,2], '#c3bda1')
  path(g,[0,-33,9,-7,3,-14,-6,2,-1,-13,-9,-10], '#84928a')
  path(g,[-14,-16,0,-33,14,-15,3,-22,1,-18,-3,-22],cream)
  g.restore()
}
function grain(g,x,y,color) {
  line(g,[x-3,y+6,x+3,y-6],color,1.4)
  for(let i=0;i<3;i++){
    const u=x-2+2*i,v=y+3-4*i
    path(g,[u,v,u-2,v-6,u+1,v-3,u+5,v-3],color)
  }
}
function field(g,k,id,occupied) {
  const rnd=seed(id)
  for(let n=0;n<28;n++){
    const x=rnd()*92-46,y=rnd()*90-45
    dot(g,x,y,1+rnd()*5,.7+rnd()*.8,n%2?'#fffed625':'#3a593414')
  }
  if(k===6){
    for(let n=0;n<9;n++){
      const x=rnd()*78-39,y=rnd()*80-40
      line(g,[x-5,y+1,x,y,x+3,y+1,x+10,y],'#b2e4ed47',.8)
    }
    return
  }
  if(k===2){
    if(!occupied)peak(g,-14,10,.9)
    peak(g,occupied?22:10,occupied?-6:7,occupied?.63:1.25)
    peak(g,occupied?-25:-4,20,.53)
  }
  if(k===1||k===5||k===0||k===2){
    const n=k===1?21:k===5?6:3
    for(let j=0;j<n;j++){
      const x=rnd()*72-36,y=55*(j/n)-19
      if(occupied&&Math.abs(x)<21)continue
      if(k===1||k===5||k===2||rnd()<.3)pine(g,x,y,.38+rnd()*(k===1?.84:.33),k===5)
      else line(g,[x-2,y-2,x,y,x+2,y-3],'#658c4b',1.1)
    }
  }
  if(k===3||k===4){
    for(let j=0;j<5;j++){
      let x=rnd()*70-35,y=rnd()*60-30
      path(g,[x-11,y+4,x,y-2,x+14,y+4,x+2,y+1],'#bb824c77')
      line(g,[x-12,y+4,x,y-2,x+14,y+4],'#fff3bd',1.3)
    }
    if(k===4)for(let j=0;j<3;j++)pine(g,15+j*5,-6+j,.48+j*.11)
  }
}
function improvement(g,k) {
  g.save();g.translate(16,-11)
  dot(g,1,1,17,6,'#23302f3b')
  if(k===1||k===7){
    path(g,[-16,-3,1,-11,14,-4,-2,5],k===1?'#e8af44':'#337194','#5a4b36',1)
    for(let j=0;j<5;j++)line(g,[-14+3*j,-4-1.35*j,0+3*j,4-1.4*j],cream,1)
  }else if(k===4){
    line(g,[-9,2,10,-6],'#86583d',5);line(g,[-9,2,10,-6],cream,2)
  }else if(k===5){
    path(g,[-9,-3,11,-3,5,2,-4,2],'#a1663c',ink,1)
    path(g,[-1,-4,-1,-16,7,-5],cream,ink,.8)
  }else{
    path(g,[-10,0,-10,-9,8,-10,9,0],'#ebd79d',ink,1)
    path(g,[-12,-9,-5,-16,7,-16,12,-9],k===2?'#604844':'#a85936',ink,.9)
    path(g,[-6,0,-6,-7,1,-7,1,0],ink)
  }
  g.restore()
}
// Resource seals are independent of improvements and roads.
function resource(g,k,x,y) {
  g.save();g.translate(x,y)
  dot(g,0,0,9.2,9.2,'#142e35','#f9f1c491',.8)
  if(k===1)grain(g,0,0,'#ffc758')
  else if(k===3){
    path(g,[-6,-2,0,-6,6,-2],cream)
    for(const n of [-4,0,4])line(g,[n,-1,n,4],cream,1.4)
    line(g,[-5,5,5,5],cream,1.3)
  }else if(k===6){
    path(g,[0,-7,4,0,4,3,1,6,-3,5,-5,1],'#4fe4f0')
  }else{
    const color=k===2?'#ef8f63':k===5?'#ffc83a':'#cb91ff'
    path(g,[-6,1,-3,-4,2,-5,6,-1,4,3,-3,5],color)
    path(g,[-6,1,-3,-4,2,-5,1,-1],cream)
    path(g,[1,-1,6,-1,4,3,-3,5],'#30243366')
  }
  g.restore()
}
function town(g,team,major){
  dot(g,1,9,29,7,'#13292252')
  for(let n=-2;n<=2;n++){
    const x=n*9,y=-20+Math.abs(n)*5
    path(g,[x-5,y,x+5,y,x+5,9,x-5,9],cream,ink,1.1)
    path(g,[x+2,y,x+5,y,x+5,9,x+2,9],'#b39d7d')
    path(g,[x-7,y,x,y-(n===0?12:7),x+7,y],team,ink,1.2)
    line(g,[x-1,y+3,x-1,y+6],ink,1.6)
  }
  path(g,[-26,0,-16,4,16,4,26,0,25,9,12,14,-12,14,-25,9], '#ebd79f',ink,1.2)
  path(g,[-13,-3,13,-3,13,14,-13,14],cream,ink,1)
  path(g,[-11,-3,10,-3,14,1,-15,1],team,ink,.9)
  path(g,[-5,14,-5,7,0,4,5,7,5,14],ink)
  line(g,[0,-30,0,-44],ink,1.55)
  path(g,[0,-44,19,-41,0,-36],team,ink,1)
  if(major){
    dot(g,24,-19,7.5,7.5,ink,'#ffd267')
    path(g,[19,-22,22,-20,24,-24,26,-20,29,-22,28,-16,20,-16],'#ffcd5d')
  }
}
function man(g,k,c){
  // Layered helmet, face, boots and distinct equipment at tactical zoom.
  const worker=k===20, civilian=k>=20, hood=k===1||k===2
  dot(g,4,19,19,5,'#2330384a')
  for(const x of [-5,5])path(g,[x-3,7,x+3,7,x+2,16,x+4,20,x-4,20],ink)
  path(g,[-9,10,-9,-2,-4,-7,6,-7,10,-1,8,12,-3,14],c,ink,1.8)
  path(g,[-6,-6,-3,1,7,13,-2,14,-9,3], '#233a4269')
  line(g,[-8,7,9,5],ink,2)
  dot(g,0,-10,8.4,9.6,'#dca676',ink,1.9)
  if(hood){
    path(g,[-11,-9,-8,-18,1,-24,11,-18,6,-17,10,-11,6,-14,-5,-14,-9,-6,-4,-2,-10,1],k===2?'#368168':c,ink,1.4)
  }else{
    path(g,[-11,-10,-7,-19,-3,-21,3,-21,8,-18,10,-12,13,-8,5,-10,-5,-10,-11,-6],civilian?'#ffcd64':'#d2e0de',ink,1.55)
    path(g,[-9,-15,8,-15,10,-12,-10,-12],c)
    line(g,[-3,-19,-5,-16],cream,1.6)
  }
  line(g,[-1,-9,6,-9],ink,1.9)
  if(worker||k===10){
    line(g,[6,16,16,-18],'#63391e',3)
    path(g,[6,-19,15,-20,24,-12,14,-15],'#bdc5be',ink,1.3)
  }else if(k===2){
    path(g,[10,-18,19,-10,22,0,19,8,10,14],null,'#774827',2.8)
    line(g,[9,-17,9,14],cream,1)
    line(g,[3,-4,25,-4],ink,1.3)
  }else if([9,11,16].includes(k)){
    line(g,[6,14,17,-18],ink,4);line(g,[9,6,13,-6],'#aea189',2.5)
  }else if(!civilian){
    line(g,[13,18,16,-16],ink,2.6)
    path(g,[12,-14,17,-25,20,-13,15,-11],'#e2f2ea',ink,1.3)
  }
  if(civilian){
    path(g,[-14,-5,-4,-3,-4,10,-15,9],'#a57843',ink,1.6)
    line(g,[-13,-1,-6,0],cream,1.6)
  }else{
    path(g,[-17,1,-10,-4,-2,-2,-1,8,-8,14,-16,9],c,ink,1.9)
    path(g,[-14,3,-10,0,-5,2,-5,6,-9,10,-13,7],ink)
    dot(g,-9,5,1.9,1.9,cream)
  }
  dot(g,12,3,3.3,3.3,'#f9ce91',ink,1)
}
function vehicle(g,k,c){
  dot(g,3,14,23,6,'#29383850')
  path(g,[-21,3,14,3,20,10,12,15,-18,15,-23,10], '#233937', ink,1.6)
  for(const x of [-16,-8,0,8,14])dot(g,x,10,3,3,'#808c83')
  path(g,[-20,5,-16,-6,9,-8,22,1,20,6],c,ink,1.5)
  path(g,[-12,-4,-9,-14,4,-14,10,-7,8,-3], '#8c9d8f',ink,1.6)
  if(k===18){
    line(g,[-4,-11,0,-26],ink,3)
    path(g,[-11,-29,-6,-21,3,-20,11,-25],'#e5f7df',ink,2)
  }else{
    const y=k===4||k===17||k===13?-24:-13
    line(g,[3,-10,25,y],ink,5)
    line(g,[5,-11,24,y-1],'#a8b4b1',2)
  }
}
function ship(g,k,c){
  dot(g,0,8,17,27,'#9beaf160')
  path(g,[0,-28,11,-9,12,15,8,25,-8,25,-12,15,-11,-9],'#c9ded9',ink,2)
  if(k>=60&&k<65){
    line(g,[0,12,0,-20],ink,2)
    path(g,[-17,-14,17,-14,11,4,-11,4],cream,ink,1.2)
    path(g,[-14,-9,15,-9,13,-5,-13,-5],c)
  }else{
    path(g,[-8,-7,8,-7,8,19,-8,19],c,ink,1.7)
    path(g,[-5,-4,5,-4,5,8,-5,8],ink)
    line(g,[0,-21,0,-6],ink,3)
  }
}
function token(g,x,y,s,k,n,c) {
  g.save();g.translate(x,y);g.scale(s,s)
  if(k<0)ship(g,-k,c)
  else if([3,4,8,12,13,14,15,17,18,19].includes(k))vehicle(g,k,c)
  else man(g,k,c)
  dot(g,0,24,n>9?14:10,9,ink,c,1.3)
  g.font='bold 14px sans-serif';g.fillStyle=cream;g.textAlign='center';g.fillText(n,0,29)
  g.restore()
}

function paintCell(g,t,adj,r,selected,hover,sprites) {
  const own=colors[t.owner], team=colors[t.camp]||own
  const zoom=r>=21, detailed=r>=34
  g.save()
  if(!zoom)sprites.overview(g,t,r)
  g.scale(r/50,r/50)
  if(zoom){
    if(r<42)sprites.landscape(g,t)
    else{
      const [lo,hi]=ground[t.terrain]
      hex(g,50+.4*50/r)
      const grad=g.createLinearGradient(-15,-46,24,35)
      grad.addColorStop(0,lo);grad.addColorStop(1,hi)
      g.fillStyle=grad;g.fill()
      g.save();g.clip()
      field(g,t.terrain,sprites.variant(t),t.pop||t.army||t.workers)
      g.restore()
    }
    const clip=t.terrain===6||t.road||t.pop||t.improvement
    if(clip){g.save();hex(g,50);g.clip()}
    if(t.terrain===6){
      for(let d=0;d<6;d++)if(adj[d]&&adj[d].terrain!==6){
        for(const [w,c] of [[20,'#59ddd350'],[10,'#89f6e480'],[4,'#fff7dacf']])
          line(g,coasts[d],c,w)
      }
    }
    if(t.road||t.pop){
      let links=0
      for(let d=0;d<6;d++)if(adj[d]&&(adj[d].road||adj[d].pop)){
        const segment=roads[d]
        line(g,segment,'#895739',5.5);line(g,segment,'#eac485',3)
        links++
      }
      if(!links&&t.road)improvement(g,4)
    }
    if(t.improvement&&t.improvement!==4)improvement(g,t.improvement)
    if(clip)g.restore()
  }
  if(zoom&&!t.live){hex(g,50);g.fillStyle='#16293d83';g.fill()}
  if(own){
    if(zoom){hex(g,50);g.fillStyle=own+'18';g.fill()}
    for(let d=0;d<6;d++)if(t.owner!==adj[d]?.owner){
      const p=borders[d]
      line(g,p,ink,Math.max(4,96/r));line(g,p,own,Math.max(2,58/r))
    }
  }
  if(zoom){hex(g,50);g.strokeStyle='#1b414947';g.lineWidth=.85*50/r;g.stroke()}
  if(selected||hover){
    hex(g,47);g.fillStyle=selected?'#ffe08332':'#fff7d820';g.fill()
    g.strokeStyle=selected?'#fff1a5':'#ffffffe0';g.lineWidth=Math.max(1,selected?135/r:62/r);g.stroke()
  }
  if(zoom){
    if(t.pop){
      g.save();g.translate(0,-4);g.scale(.87,.87);town(g,own,t.capital);g.restore()
    }
    if(detailed && t.resource)resource(g,t.resource,-22,-18)
    let pieces=[]
    if(t.army)pieces.push([t.kind,t.army,team])
    if(t.workers)pieces.push([20,t.workers,team])
    if(t.settlers)pieces.push([21,t.settlers,team])
    if(t.ship>=0)pieces.push([-t.vessel,1,colors[t.ship]])
    if(pieces.length){
      let space=pieces.length>2?21:32
      const sz=t.pop?.49:pieces.length>2?.58:pieces.length===2?.8:1.08
      pieces.forEach(([kind,num,c],j)=>token(g,(j-(pieces.length-1)/2)*space,t.pop?11:0,sz,kind,num,c))
    }
  }else if(t.pop||t.army||t.workers||t.ship>=0||t.settlers){
    const color=colors[t.ship]||team
    if(t.pop)path(g,[0,-34,32,0,0,35,-32,0],color,ink,7)
    else dot(g,0,0,17,17,color,ink,8)
  }
  g.restore()
}

// Paint these after the terrain so the next row of hexes cannot clip a name.
function cityLabel(g,x,y,r,t){
  g.save();g.translate(x,y+.74*r)
  g.font='bold '+clamp(.24*r,9,19)+'px system-ui'
  const tag=t.name+'  '+t.pop
  const w=g.measureText(tag).width+10,h=clamp(.34*r,14,27)
  if(w>r*1.42)g.scale(r*1.42/w,1)
  g.fillStyle=ink;g.fillRect(-w/2,-h/2,w,h)
  g.fillStyle=colors[t.owner];g.fillRect(-w/2,-h/2,w,1)
  g.fillStyle=cream;g.textAlign='center';g.textBaseline='middle'
  g.fillText(tag,0,.2);g.restore()
}

// A bounded sprite sheet for the world view and mid zoom. There are 70
// combinations of terrain, visibility and ownership. The 32 field variants
// per terrain use the same seed at all zoom levels, so trees stay put.
function artwork(){
  const sheet=document.createElement('canvas')
  sheet.width=2048;sheet.height=1088
  const g=sheet.getContext('2d')
  const ready=new Set()
  const size=64,side=32
  let overviewRadius=0
  function overview(out,t,r){
    // Leave room for the fixed-width hex outline on narrow phones.
    const radius=Math.min(28,30/(1+.43/r))
    if(overviewRadius!==r){
      overviewRadius=r
      g.clearRect(0,0,sheet.width,3*size)
      for(let id=0;id<ground.length*10;id++){
        const x=(id%side+.5)*size,y=(Math.floor(id/side)+.5)*size
        g.save();g.translate(x,y);g.scale(radius,radius)
        hex(g,1+.4/r)
        g.fillStyle=ground[Math.floor(id/10)][0];g.fill()
        hex(g,1)
        if(id%10<5){g.fillStyle='#16293d83';g.fill()}
        if(id%5){g.fillStyle=colors[id%5-1]+'60';g.fill()}
        g.strokeStyle='#1b414947';g.lineWidth=.85/r;g.stroke()
        g.restore()
      }
    }
    const id=t.terrain*10+(t.live?5:0)+(t.owner??-1)+1, half=r*32/radius
    out.drawImage(sheet,(id%side)*size,Math.floor(id/side)*size,size,size,-half,-half,half*2,half*2)
  }
  const variant=t=>((t.i*13+Math.floor(t.i/STRIDE)*7)%32)
  const key=t=>96+variant(t)+(t.terrain*2+Number(!!(t.pop||t.army||t.workers)))*32
  function prepare(t){
    const id=key(t)
    if(ready.has(id))return
    ready.add(id)
    const x=(id%side)*size,y=Math.floor(id/side)*size
    g.save();g.translate(x+size/2,y+size/2);g.scale(.6,.6)
    g.lineJoin='round';g.lineCap='round'
    const [lo,hi]=ground[t.terrain]
    hex(g,51)
    const grad=g.createLinearGradient(-15,-46,24,35)
    grad.addColorStop(0,lo);grad.addColorStop(1,hi)
    g.fillStyle=grad;g.fill();g.clip()
    field(g,t.terrain,variant(t),t.pop||t.army||t.workers)
    g.restore()
  }
  function landscape(out,t){
    const id=key(t)
    const half=size/.6/2
    out.drawImage(sheet,(id%side)*size,Math.floor(id/side)*size,size,size,-half,-half,half*2,half*2)
  }
  return {overview,landscape,prepare,variant}
}

export function atlas(canvas, choose, cancel) {
  let w=1,h=1,cols=0,rows=0,scale=72,x=0,y=0,frame=0,selected=-1,hover=-1
  let scroll=false,focusMode=false,fit=false,dead=false
  const points=new Map(), g=canvas.getContext('2d'), sprites=artwork()
  let cells=new Map()
  const adjacent=new Array(6)
  const within=()=>Math.min(w/(DX*(cols+.6)),h/(DY*rows+1))*.97
  const normal=()=>clamp(Math.min(w/9,h/7.65),42,104)
  const tileX=(i)=>DX*(i%STRIDE+.5*(Math.floor(i/STRIDE)%2))
  const tileY=(i)=>DY*Math.floor(i/STRIDE)
  function index(col,row) {
    if(cols>=72)col=((col%cols)+cols)%cols
    return row<0||col<0||row>=rows||col>=cols?-1:row*STRIDE+col
  }
  // Only inspect visible cells. The six-entry scratch array is consumed inline.
  function neighbors(i){
    const a=i%STRIDE,b=Math.floor(i/STRIDE),offset=a+b%2
    adjacent[0]=cells.get(index(offset,b-1));adjacent[1]=cells.get(index(a+1,b))
    adjacent[2]=cells.get(index(offset,b+1));adjacent[3]=cells.get(index(offset-1,b+1))
    adjacent[4]=cells.get(index(a-1,b));adjacent[5]=cells.get(index(offset-1,b-1))
    return adjacent
  }
  function constrain(){
    if(!cols)return
    const mx=DX*(cols-.5)/2,my=DY*(rows-1)/2
    if(fit){scale=within();x=mx;y=my;return}
    scale=clamp(scale,within(),Math.max(225,within()))
    if(cols>=72)x=((x%(cols*DX))+cols*DX)%(cols*DX)
    else x=clamp(x,0,mx*2)
    y=clamp(y,0,my*2)
    if(w/scale>DX*(cols+.5))x=mx
    if(h/scale>DY*rows+.5)y=my
  }
  function region(left,topEdge,right,bottomEdge){
    g.clearRect(left,topEdge,right-left,bottomEdge-topEdge)
    g.lineJoin='round';g.lineCap='round'
    const labels=[]
    const top=Math.max(0,Math.floor((y+(topEdge-h/2)/scale-1)/DY))
    const bottom=Math.min(rows-1,(y+(bottomEdge-h/2)/scale+1)/DY)
    let start=Math.floor((x+(left-w/2)/scale-1)/DX)-1,end=Math.ceil((x+(right-w/2)/scale+1)/DX)
    if((cols<72)||fit){start=Math.max(start,0);end=Math.min(end,cols-1)}
    // Populate the backing sheet before sampling it, to avoid switching
    // rendering targets for each newly exposed tile during a drag.
    if(scale>=21&&scale<42){
      for(let row=top;row<=bottom;row++)for(let col=start;col<=end;col++){
        const t=cells.get(index(col,row))
        if(t)sprites.prepare(t)
      }
    }
    for(let row=top;row<=bottom;row++){
      for(let col=start;col<=end;col++){
        const px=w/2+(DX*(col+(row%2)/2)-x)*scale,py=h/2+(row*DY-y)*scale
        const i=index(col,row),t=cells.get(i)
        g.save();g.translate(px,py)
        if(!t){
          hex(g,scale+.15)
          g.fillStyle=(i*11%13<5)?'#153038':'#16333b';g.fill()
          if(scale>8){
            g.strokeStyle='#61878825';g.lineWidth=1;g.stroke()
            if(scale>34){dot(g,0,0,1.1,1.1,'#9fc2c335')}
          }
        }else{
          paintCell(g,t,neighbors(i),scale,i===selected,i===hover,sprites)
          if(t.pop&&scale>=21)labels.push([px,py,t])
        }
        g.restore()
      }
    }
    for(const [px,py,t] of labels)cityLabel(g,px,py,scale,t)
  }
  let full=true,paintedHover=-1,dpr=1
  function draw(){
    frame=0
    if(!cols||!w||!h)return
    if(full){
      constrain();region(0,0,w,h)
      full=false
    }else if(hover!==paintedHover){
      // Restore the old hex and paint the new highlight behind units and
      // labels. Clip on device pixels so partial paints cannot leave seams.
      for(const i of [paintedHover,hover]){
        if(!cells.has(i))continue
        const py=h/2+(tileY(i)-y)*scale,rad=scale+3,period=cols*DX*scale
        let px=w/2+(tileX(i)-x)*scale
        if(cols>=72&&!fit)px-=Math.floor((px+rad)/period)*period
        for(;px<w+rad;px+=period){
          const x1=Math.floor((px-rad)*dpr)/dpr,y1=Math.floor((py-rad)*dpr)/dpr
          const len=Math.ceil(rad*2*dpr+1)/dpr
          g.save();g.beginPath();g.rect(x1,y1,len,len);g.clip()
          region(x1,y1,x1+len,y1+len);g.restore()
          if(cols<72||fit)break
        }
      }
    }
    paintedHover=hover
  }
  function repaint(all=true){
    if(all)full=true
    if(!frame&&!dead)frame=requestAnimationFrame(draw)
  }
  function resize(){
    dpr=Math.min(devicePixelRatio||1,2)
    w=canvas.clientWidth;h=canvas.clientHeight
    if(!w||!h)return
    canvas.width=Math.round(w*dpr);canvas.height=Math.round(h*dpr)
    g.setTransform(dpr,0,0,dpr,0,0)
    if(focusMode)scale=normal()
    repaint()
  }
  function pick(px,py){
    const a=x+(px-w/2)/scale,b=y+(py-h/2)/scale
    let result=-1,nearest=1.00001
    const row=Math.round(b/DY)
    for(let j=row-1;j<=row+1;j++){
      if(j<0||j>=rows)continue
      const col=Math.round(a/DX-(j%2)*.5)
      const dist=(a-DX*(col+(j%2)*.5))**2+(b-j*DY)**2
      if(dist<nearest){nearest=dist;result=index(col,j)}
    }
    return result
  }
  function zoom(f,cx=w/2,cy=h/2,ux=cx,uy=cy){
    if(!cols)return
    const prev=scale
    scale=clamp(scale*f,within(),Math.max(225,within()))
    fit=scale<=within();focusMode=false
    x+=(cx-w/2)/prev-(ux-w/2)/scale
    y+=(cy-h/2)/prev-(uy-h/2)/scale
    constrain();repaint()
  }
  function focus(i){
    if(i<0)return
    x=tileX(i);y=tileY(i)
    scale=fit?normal():Math.max(normal(),scale)
    focusMode=scale===normal();fit=false;repaint()
  }
  function recenter(i){
    focusMode=true;scale=normal();focus(i)
  }
  function update(state,chosen,indexed){
    const fresh=!cols
    cols=state.cols;rows=state.rows;selected=chosen
    cells=indexed||new Map(state.tiles.map(t=>[t.i,t]))
    if(fresh)recenter(selected>=0?selected:cells.keys().next().value??0)
    repaint()
  }
  const ro=new ResizeObserver(resize);ro.observe(canvas);resize()
  const events=new AbortController()
  const on=(type,handler)=>canvas.addEventListener(type,handler,{signal:events.signal,passive:false})
  function local(e){
    const r=canvas.getBoundingClientRect()
    return {x:e.clientX-r.left,y:e.clientY-r.top}
  }
  function gesture(){
    const [a,b]=points.values()
    if(!b)return {...a,d:1}
    return {x:(a.x+b.x)/2,y:(a.y+b.y)/2,d:Math.max(1,Math.hypot(a.x-b.x,a.y-b.y))}
  }
  let origin
  on('wheel',e=>{
    e.preventDefault();const p=local(e)
    zoom(Math.exp(-clamp(e.deltaY*(e.deltaMode?16:1)*.002,-.32,.32)),p.x,p.y)
  })
  on('contextmenu',e=>e.preventDefault())
  on('pointerdown',e=>{
    if(e.button===2){cancel();return}
    if(e.button!==0||!cols)return
    canvas.setPointerCapture(e.pointerId)
    points.set(e.pointerId,local(e));origin=gesture();scroll=points.size>1
  })
  on('pointermove',e=>{
    const p=local(e)
    if(!points.has(e.pointerId)){
      if(!points.size&&e.pointerType==='mouse'){
        const i=pick(p.x,p.y)
        if(hover!==i){hover=i;repaint(false)}
      }
      return
    }
    const old=gesture()
    points.set(e.pointerId,p)
    const now=gesture()
    if(!scroll&&Math.hypot(now.x-origin.x,now.y-origin.y)<5)return
    scroll=true
    if(hover!==-1){hover=-1;repaint(false)}
    if(!fit||points.size>1)zoom(now.d/old.d,old.x,old.y,now.x,now.y)
  })
  on('pointerleave',()=>{hover=-1;repaint(false)})
  on('pointerup',e=>{
    if(!points.delete(e.pointerId)||scroll||points.size)return
    const p=local(e),i=pick(p.x,p.y)
    if(i<0)return
    if(scale<21)recenter(i)
    else choose(i)
  })
  on('pointercancel',e=>points.delete(e.pointerId))
  on('lostpointercapture',e=>points.delete(e.pointerId))
  on('keydown',e=>{
    const v={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[e.key]
    if(!v)return
    e.preventDefault();x+=v[0]*1.4;y+=v[1]*1.4;repaint()
  })
  return {
    update,focus,recenter,zoom,
    select(i){selected=i;repaint()},
    toggle(){if(fit)recenter(selected);else {fit=true;repaint()}},
    destroy(){dead=true;ro.disconnect();events.abort();cancelAnimationFrame(frame)}
  }
}
