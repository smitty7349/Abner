import {loadRoster, terrainPlate, colors, gold, pitch, treeTile} from './abner-art.js';

const tau=Math.PI*2, clamp=(v,a,b)=>Math.max(a,Math.min(v,b));
const clock=t=>Math.floor(Math.max(0,t)/60)+':'+String(Math.floor(Math.max(0,t)%60)).padStart(2,'0');
const building=k=>k>=14&&k<=26;
const escape=t=>String(t).replace(/[&<>"']/g,v=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[v]);
const letter=i=>String.fromCharCode(i+65);
const terrain=['Grassland','Road','Ridge','Marsh','Shoal','Sea','Salt flat','Reeds'];
// Scenery is sorted by depth. Ground marks are generated in row order with
// jitter inside each row, so only compare their integer row numbers.
function firstRow(items,row){
    let lo=0,hi=items.length;
    while(lo<hi){
        const mid=(lo+hi)>>>1;
        if(items[mid].z<row)lo=mid+1;else hi=mid;
    }
    return lo;
}
const icons={
    plus:'M5 12H19M12 5V19',minus:'M5 12H19',
    fit:'M4 9V4H9M15 4H20V9M20 15V20H15M9 20H4V15',
    select:'M4 8V4H8M16 4H20V8M20 16V20H16M8 20H4V16M9 9H15V15H9Z',
    hq:'M3 20H21L18 9L12 5L6 9ZM12 5V2M8 20V14H16V20',
    metal:'M5 16L10 7H18L22 16L17 20H8L3 17ZM10 7L14 14H22M14 14L10 20',
    power:'M14 2L4 14H11L10 22L20 10H13Z',
    army:'M5 17L12 4L19 17L12 14ZM5 21L12 18L19 21',
    build:'M4 8L12 3L20 8V17L12 22L4 17ZM4 8L12 13L20 8M12 13V22',
    stop:'M6 6H18V18H6Z',close:'M6 6L18 18M6 18L18 6',
    help:'M12 21A9 9 0 1 0 12 3A9 9 0 1 0 12 21M9 9C9 5 16 5 15 9C15 11 12 11 12 14M12 17H12.01',
    back:'M13 5L6 12L13 19M6 12H21',
    follow:'M4 19L11 12L4 5M13 19L20 12L13 5',
    up:'M5 12L12 5L19 12M5 19L12 12L19 19'
};
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+icons[k]+'"/></svg>';
const button=(op,title,icon='',label=title,cls='')=>'<button type="button" class="'+cls+'" data-op="'+op+'" title="'+escape(title)+'" aria-label="'+escape(title)+'">'+(icon?svg(icon):'')+label+'</button>';
const square=(op,title,icon)=>button(op,title,icon,'','ar-square');

export function mount(root,ctx){
    const seat=ctx.seat, players=ctx.players;
    const pace=ctx.settings?.rules?.pace??100;
    const baseTime=seconds=>Math.round(seconds*1000/pace)/10+'s base';
    const wrap=document.createElement('section');
    wrap.className='abner';
    wrap.style.setProperty('--team',colors[seat]);
    wrap.innerHTML=`
        <canvas class="ar-map" tabindex="0" aria-label="Abner battlefield. Drag to pan, wheel or pinch to zoom."></canvas>
        <div class="ar-starting">Charting the coastline…</div>
        <div class="ar-top">
            <div class="ar-econ">
                <div title="Metal and income per second">${svg('metal')}<span>Metal<b data-metal></b></span></div>
                <div title="Power used and capacity">${svg('power')}<span>Power<b data-power></b></span></div>
            </div>
            <div class="ar-scores"></div>
            <div class="ar-clock"><span data-field></span><b data-clock></b>${square('help','Field guide','help')}</div>
        </div>
        <div class="ar-tools">
            ${square('zoomin','Zoom in','plus')}${square('zoomout','Zoom out','minus')}${square('fit','World map (M)','fit')}
            ${square('box','Drag to select a squad','select')}${square('hq','Go to headquarters (H)','hq')}
        </div>
        <div class="ar-mini"><canvas aria-label="Tactical minimap"></canvas></div>
        <div class="ar-shortcuts"></div>
        <div class="ar-deck"></div>
        <div class="ar-palette" hidden></div>
        <div class="ar-help" hidden></div>
        <div class="ar-finish" hidden></div>`;
    root.append(wrap);
    const $=sel=>wrap.querySelector(sel), mapCanvas=$('.ar-map'), mini=$('.ar-mini canvas');
    const p=mapCanvas.getContext('2d'), m=mini.getContext('2d');
    const deck=$('.ar-deck'), palette=$('.ar-palette');
    const cam={x:0,z:0,zoom:16};
    const scenery=[], ground=[];
    let forest=null,miniView=null;
    let W=0,H=0,scale=1,map,bitmap,kinds,state,roster,initialized=false,closed=false;
    let selected=[], page='',pending=null,box=false,targetMode='',overview=false,previous=null;
    let drag=null,pinch=null,pointer=null,lastTap=null,miniDrag=false,ping=null;
    let unitsById=new Map(),prior=new Map(),received=0,frameGap=window.abnerOnline?200:100,lastDeck='',lastQuick='',frame=0,lastFrame=0;
    const pointers=new Map(), handlers=new AbortController();
    const on=(e,type,fn)=>e.addEventListener(type,fn,{signal:handlers.signal,passive:false});
    const tell=msg=>{if(!closed)ctx.toast(msg);};
    const toWorld=(x,y)=>({x:(x-W/2)/cam.zoom+cam.x,z:(y-H/2)/(pitch*cam.zoom)+cam.z});
    const sx=x=>(x-cam.x)*cam.zoom+W/2,sy=z=>(z-cam.z)*cam.zoom*pitch+H/2;
    const list=()=>selected.map(id=>unitsById.get(id)).filter(Boolean);
    const own=()=>state.units.filter(e=>e.side===seat);
    const targetZoom=()=>clamp(Math.min(W/34,H/27),9,36);
    const fit=()=>Math.min((W-20)/map.width,Math.max(120,H-(W<680?177:166))/(map.height*pitch));
    const model=u=>u.model??u.k;
    const info=k=>kinds[k]||{name:'Contact',size:1};
    function resize(){
        W=Math.max(1,wrap.clientWidth);H=Math.max(1,wrap.clientHeight);
        scale=Math.min(devicePixelRatio||1,2);
        mapCanvas.width=W*scale;mapCanvas.height=H*scale;p.setTransform(scale,0,0,scale,0,0);
        if(initialized&&overview)fitAll();
    }
    const observer=new ResizeObserver(resize);observer.observe(wrap);resize();
    const deckSize=new ResizeObserver(()=>{
        wrap.style.setProperty('--deck-height',deck.offsetHeight+'px');
    });
    deckSize.observe(deck);
    function limit(){
        cam.x=clamp(cam.x,0,map.width);cam.z=clamp(cam.z,0,map.height);
    }
    function fitAll(){
        overview=true;cam.zoom=fit();cam.x=map.width/2;cam.z=map.height/2+31/cam.zoom;
    }
    function focus(u){
        overview=false;cam.zoom=Math.max(targetZoom(),cam.zoom);
        cam.x=u.x;cam.z=u.z+Math.min(45,H*.065)/cam.zoom;
        limit();
    }
    function zoomAt(x,y,factor,anchor=toWorld(x,y)){
        const next=clamp(cam.zoom*factor,fit(),56);
        if(next<=fit()&&factor<1){fitAll();return;}
        overview=false;cam.zoom=next;
        cam.x=anchor.x-(x-W/2)/next;cam.z=anchor.z-(y-H/2)/(next*pitch);
        limit();
    }
    function setFocus(units){
        if(!units.length){tell('No matching units available.');return;}
        choose(units);focus(units[0]);
    }
    function choose(units){
        if(units.length>128){units=units.slice(0,128);tell('Selected the first 128 units.');}
        selected=units.map(e=>e.id); page='';pending=null;box=false;targetMode='';
        refresh();
    }
    function terrainAt(point){
        return terrain[+map.terrain[Math.floor(point.z)*map.width+Math.floor(point.x)]]||'Outside the battlefield';
    }
    function snap(point){
        if(pending!==15)return point;
        let at=point,best=Math.max(4,24/cam.zoom);
        for(const [x,z] of map.ores){
            const d=Math.hypot(x-point.x,z-point.z);
            if(d<best){at={x,z};best=d;}
        }
        return at;
    }
    function paintLand(){
        bitmap=terrainPlate(map);
        const tiles=[treeTile(false,map.biome===2),treeTile(true,map.biome===2)];
        for(const [k,x,z,size] of map.scenery||[]){
            scenery.push({x,z,tile:tiles[+(k===31)],size:clamp(size*1.7,.8,2.3)});
        }
        scenery.sort((a,b)=>a.z-b.z);
        // Repeatable, sparse ground detail stays sharp at tactical zoom.
        for(let i=0;i<map.terrain.length;i++){
            if(!'027'.includes(map.terrain[i]))continue;
            const mixed=Math.imul(i^0x55ab,0x7feb352d);
            const hash=Math.imul(mixed^(mixed>>>16),0x846ca68b)>>>0;
            if((hash&3)!==1)continue;
            ground.push({x:i%map.width+((hash>>10)&255)/256,z:Math.floor(i/map.width)+(hash>>>24)/256});
        }
        mini.width=360;mini.height=360*map.height/map.width;
    }
    function drawScenery(q,x0,y0,onScreen){
        if(q<6){
            // The strategic view can include over 28,000 trees and rocks.
            // Composite once at four pixels per cell with a gutter for the
            // edges. Keep full-resolution sprites at tactical zoom.
            const density=4,pad=3*density;
            if(!forest){
                forest=document.createElement('canvas');
                forest.width=map.width*density+pad*2;
                forest.height=Math.ceil(map.height*density*pitch)+pad*2;
                const layer=forest.getContext('2d');
                for(const {x,z,tile,size} of scenery){
                    const r=density*size;
                    layer.drawImage(tile,x*density+pad-r*.35,z*density*pitch+pad-r*pitch,r,r*1.32*pitch);
                }
            }
            const ratio=q/density;
            p.drawImage(forest,x0-pad*ratio,y0-pad*ratio,forest.width*ratio,forest.height*ratio);
            return;
        }
        for(let i=firstRow(scenery,-y0/(q*pitch)-3);i<scenery.length;i++){
            const {x,z,tile,size}=scenery[i];
            const px=sx(x),py=sy(z),r=q*size;
            if(py>H+q*3)break;
            if(onScreen(px,py,r))p.drawImage(tile,px-r*.35,py-r*pitch,r,r*1.32*pitch);
        }
    }
    function init(){
        if(closed||!map||!state||!kinds||initialized)return;
        initialized=true;
        $('.ar-starting').remove();
        $('[data-field]').textContent=map.name;
        const hq=own().find(e=>e.k===14)||own()[0];
        cam.zoom=targetZoom();
        if(hq)setFocus([hq]);else {fitAll();refresh();}
        frame=requestAnimationFrame(draw);
    }
    Promise.all([ctx.send('map'),ctx.send('catalog')]).then(([land,catalog])=>{
        if(closed)return;
        map=land;kinds=catalog.kinds;paintLand();init();
    }).catch(error=>{if(!closed&&$('.ar-starting'))$('.ar-starting').textContent=error.message;});
    loadRoster().then(render=>{if(!closed){roster=render;lastDeck='';refresh();}}).catch(()=>{});
    function update(snapshot){
        if(closed)return;
        prior=unitsById;
        state=snapshot;
        unitsById=new Map(state.units.map(u=>[u.id,u]));
        const arrival=performance.now();
        if(received&&arrival-received>40)frameGap=.7*frameGap+.3*clamp(arrival-received,80,350);
        received=arrival;
        const count=selected.length;
        selected=selected.filter(id=>unitsById.get(id)?.side===seat);
        if(count&&!selected.length){page='';pending=null;targetMode='';}
        if(!initialized)init();else refresh();
    }
    async function order(op,...args){
        try{
            const res=await ctx.send(op,...args);
            if(res?.message)tell(res.message);
            return true;
        }catch(err){tell(err.message);return false;}
    }
    function round(v){return Math.round(v*100);}
    function hit(x,y){
        let best=Infinity,unit=null;
        for(const u of state.units){
            const size=info(u.k).size||1;
            const lift=info(u.k).domain===2&&cam.zoom>=6?Math.min(cam.zoom*.72,22):0;
            const d=Math.hypot(sx(u.x)-x,sy(u.z)-y-lift-(building(u.k)?.48:0)*cam.zoom);
            if(d<Math.max(15,size*cam.zoom*1.32)&&d<best){unit=u;best=d;}
        }
        return unit;
    }
    async function clickField(x,y,right,add){
        const u=hit(x,y);
        const point=snap(toWorld(x,y));
        if(point.x<0||point.z<0||point.x>=map.width||point.z>=map.height)return;
        if(pending!==null){
            if(right){choose(list());return;}
            const k=pending;
            if(await order('build',selected[0],k,round(point.x),round(point.z))){
                ping={...point,start:performance.now()};
                if(!add&&pending===k)pending=null;
                refresh();
            }
            return;
        }
        if(page){page='';refresh();return;}
        const mobiles=list().filter(a=>!building(a.k));
        if(targetMode==='hold'||targetMode==='patrol'){
            const mode=targetMode;
            if(await order(mode,round(point.x),round(point.z),0,...mobiles.map(a=>a.id))){
                ping={...point,start:performance.now()};
                if(mode===targetMode){targetMode='';refresh();}
                tell(mode==='hold'?'Guarding position.':'Patrolling back and forth.');
            }
            return;
        }
        const friendly=u?.side===seat&&!building(u.k);
        const boarding=friendly&&[9,48].includes(u.k)&&mobiles.some(a=>info(a.k).domain===0&&a.k!==40);
        if(targetMode==='follow'||(right&&friendly&&mobiles.length&&!boarding)){
            if(!friendly)return tell('Choose a friendly mobile unit to lead.');
            const escorts=mobiles.filter(a=>a.id!==u.id);
            if(!escorts.length)return tell('Choose another unit to lead.');
            const selection=selected;
            if(await order('follow',u.id,...escorts.map(a=>a.id))){
                if(selected.join()===selection.join())choose(escorts);
                tell('Following '+info(u.k).name+' #'+u.id);
            }
            return;
        }
        if(!right&&u?.side===seat){
            if(add&&!building(u.k)){
                let next=list().filter(a=>!building(a.k)&&a.id!==u.id);
                if(!selected.includes(u.id))next.push(u);
                choose(next);
            }else if(!building(u.k)&&lastTap?.id===u.id&&performance.now()-lastTap.t<410){
                choose(own().filter(a=>a.k===u.k));
            }else choose([u]);
            lastTap={id:u.id,t:performance.now()};return;
        }
        const movers=mobiles.map(a=>a.id);
        if(movers.length){
            const repair=u&&u.side===seat&&building(u.k)&&mobiles.every(a=>a.k===12);
            const target=u&&(u.side!==seat||boarding||repair)?u.id:0;
            if(await order('move',round(point.x),round(point.z),target,...movers)){
                ping={...point,attack:!!target&&u.side!==seat,start:performance.now()};
            }
        }else if(u)tell(players[u.side].name+' · '+info(u.k).name+' · '+Math.ceil(u.hp)+' HP');
        else if(overview){focus(point);}
        else if(right||!selected.length)tell(terrainAt(point));
        else choose([]);
    }
    function pointFor(e){
        const b=mapCanvas.getBoundingClientRect();return {x:e.clientX-b.left,y:e.clientY-b.top};
    }
    function fingers(){
        const [a,b]=pointers.values();
        return {x:(a.x+b.x)*.5,y:(a.y+b.y)*.5,dist:Math.max(1,Math.hypot(a.x-b.x,a.y-b.y))};
    }
    on(mapCanvas,'contextmenu',e=>e.preventDefault());
    on(mapCanvas,'wheel',e=>{
        if(!initialized)return;
        e.preventDefault();const pt=pointFor(e);
        zoomAt(pt.x,pt.y,Math.exp(clamp(-e.deltaY*.002,-.6,.6)));
    });
    on(mapCanvas,'pointerdown',e=>{
        if(!initialized)return;
        mapCanvas.setPointerCapture(e.pointerId);pointer=pointFor(e);
        pointers.set(e.pointerId,pointer);
        if(pointers.size>=2){drag=null;pinch=fingers();return;}
        drag={...pointer,oldX:cam.x,oldZ:cam.z,box:box||e.shiftKey,right:e.button===2,held:false};
    });
    on(mapCanvas,'pointermove',e=>{
        pointer=pointFor(e);
        if(!pointers.has(e.pointerId))return;
        pointers.set(e.pointerId,pointer);
        if(pinch&&pointers.size>=2){
            const f=fingers();zoomAt(f.x,f.y,f.dist/pinch.dist,toWorld(pinch.x,pinch.y));pinch=f;return;
        }
        if(!drag)return;
        const dx=pointer.x-drag.x,dy=pointer.y-drag.y;
        if(Math.hypot(dx,dy)>6)drag.held=true;
        if(!drag.held||drag.box)return;
        cam.x=drag.oldX-dx/cam.zoom;cam.z=drag.oldZ-dy/(cam.zoom*pitch);overview=false;limit();
    });
    on(mapCanvas,'pointercancel',e=>{pointers.delete(e.pointerId);drag=null;pinch=null;});
    on(mapCanvas,'pointerleave',()=>{if(!drag)pointer=null;});
    on(mapCanvas,'pointerup',e=>{
        pointers.delete(e.pointerId);pinch=null;
        const start=drag;drag=null;
        if(!start)return;
        const {x,y}=pointFor(e);
        if(!start.held)clickField(x,y,start.right,e.shiftKey);
        else if(start.box){
            const squad=own().filter(u=>!building(u.k)&&(sx(u.x)-x)*(sx(u.x)-start.x)<=0&&(sy(u.z)-y)*(sy(u.z)-start.y)<=0);
            choose(squad);
        }
    });
    function navigate(e){
        const b=mini.getBoundingClientRect();
        if(overview)cam.zoom=targetZoom();
        overview=false;
        cam.x=(e.clientX-b.left)/b.width*map.width;
        cam.z=(e.clientY-b.top)/b.height*map.height; limit();
    }
    on(mini,'pointerdown',e=>{miniDrag=true;mini.setPointerCapture(e.pointerId);navigate(e);});
    on(mini,'pointermove',e=>{if(miniDrag)navigate(e);});
    on(mini,'pointerup',()=>miniDrag=false);
    on(mini,'pointercancel',()=>miniDrag=false);

    function scoreBoard(){
        const scores=state.scores.map((n,i)=>'<span style="color:'+colors[i]+'"><i>'+escape(players[i]?.name||'AI')+'</i> '+Math.floor(n)+'</span>').join('');
        const html=scores+(state.goal?'<small> / '+state.goal+'</small>':'');
        const board=$('.ar-scores');
        if(board.dataset.key!==html){board.innerHTML=html;board.dataset.key=html;}
        $('[data-clock]').textContent=clock(state.limit-state.time);
        $('[data-metal]').textContent=Math.floor(state.metal)+'  +'+state.income;
        const power=$('[data-power]');power.textContent=state.power+' / '+state.capacity;
        power.style.color=state.power>=state.capacity?'#ffc65e':'';
    }
    const btn=(op,label,icon='',cls='')=>button(op,label,icon,escape(label),cls);
    function refresh(){
        if(!initialized||closed)return;
        scoreBoard();
        const idle=own().filter(u=>!building(u.k)&&u.idle).length;
        const quick=btn('engineer','Engineers','build')+btn('idle','Idle '+idle)+btn('army','Army','army');
        if(quick!==lastQuick){$('.ar-shortcuts').innerHTML=quick;lastQuick=quick;}
        $('[data-op=box]').classList.toggle('ar-active',box);
        wrap.classList.toggle('ar-placing',pending!==null||box||!!targetMode);
        if(state.winner>=0&&!wrap.dataset.finished){
            wrap.dataset.finished='1';
            const finish=$('.ar-finish');finish.hidden=false;
            finish.innerHTML='<h2>'+(state.winner===seat?'Victory':state.winner>=players.length?'Draw':'Defeat')+'</h2><p>'+escape(state.reason)+'</p>'+
                state.scores.map((n,i)=>'<p style="color:'+colors[i]+'">'+escape(players[i]?.name||'AI')+' · '+Math.floor(n)+'</p>').join('')+
                btn('review','Review map')+btn('leave',ctx.practice?'Back to lobby':'Leave room','','ar-primary');
        }
        const group=list(),u=group[0],k=u?.k,kind=u&&info(k);
        let header='',sub='',actions='',detail='';
        if(targetMode){
            header={follow:'Choose a leader',hold:'Choose a guard post',patrol:'Choose a patrol endpoint'}[targetMode];
            sub={follow:'Tap a friendly mobile unit. The leader keeps its orders.',hold:'Tap a position to move there and stand guard.',patrol:'Tap to patrol between here and the destination.'}[targetMode];
            actions=btn('cancel','Cancel','close');
        }else if(pending!==null){
            header='Place '+info(pending).name;
            sub=pending===15?'Choose a gold ore deposit.':info(pending).domain===1?'Choose open water.':'Tap a clear site. Drag to pan.';
            actions=btn('cancel','Cancel','close');
        }else if(!u){
            header='Hold the outposts';sub='Capture A–'+letter(state.posts.length-1)+' with ground or naval units. Select a unit or your HQ.';
            actions=btn('hq','Go to HQ','hq','ar-primary');
        }else{
            const multi=group.length>1, available=u.progress>=1;
            header=multi?group.length+' units':kind.name;
            sub=multi?'Tap ground to move or an enemy to attack.':kind.hint;
            if(!multi){
                const queued=u.queue?.length;
                const level=u.tier?'T'+u.tier+'   ·   ':'';
                detail=level+Math.ceil(u.hp)+' / '+Math.ceil(u.maxHp)+' HP';
                if(!available)sub='Construction · '+Math.floor(u.progress*100)+'%';
                else if(queued){
                    const pause=['Power','Metal','Tech'].includes(u.job)?' · Needs '+u.job:'';
                    sub=info(u.queue[0]).name+' · '+Math.round(u.work*100)+'% · '+queued+' queued'+pause;
                    actions+=btn('remove','Cancel order');
                }else if(u.orders)sub=u.orders+' '+(u.orders===1?'order':'orders')+' · '+kind.hint;
                else if(k===14)sub='Train an engineer and claim gold ore sites.';
                if(available){
                    if(kind.train?.length)actions=btn('train','Train','army','ar-primary')+actions;
                    if(kind.build?.length)actions+=btn('build','Build','build',kind.train?.length?'':'ar-primary');
                    if(u.cost>0)actions+=btn('upgrade',u.upgradePending?'Cancel upgrade':'Upgrade '+Math.ceil(u.cost),'up');
                }
            }else{
                detail=group.filter(a=>a.idle).length+' idle';
            }
            if(!building(k)&&available){
                const followers=group.filter(a=>a.follow>0);
                const leader=unitsById.get(followers[0]?.follow);
                const count=multi?0:own().filter(a=>a.follow===u.id).length;
                actions=btn('follow','Follow','follow')+actions+btn('stop','Stop','stop');
                if(k!==12||multi){
                    const modes=['Balanced','Defense','Attack'];
                    actions+=btn('patrol','Patrol')+btn('hold','Hold')+btn('stance',modes[u.stance||0]+' ›');
                }
                if(!multi)actions+=btn('type','All of type');
                if(!u.orders&&!multi&&k!==12)sub='Tap ground to move or an enemy to attack.';
                if(!multi&&u.cargo)sub=u.cargo+' passengers · Choose a destination to unload.';
                if(leader){
                    const shared=followers.every(a=>a.follow===leader.id);
                    sub=(multi?followers.length+' following ':'Following ')+(shared?info(leader.k).name+' #'+leader.id:'separate leaders')+' · Stop to detach';
                    if(shared)actions=btn('leader','Find leader')+actions;
                }else if(count)sub='Leading '+count+' · '+sub;
            }
        }
        // Leave the controls in place while progress and balances change.
        const deckKey=[header,actions,group.length].join('|');
        if(deckKey!==lastDeck){
            deck.innerHTML='<div class="ar-name"><strong>'+escape(header)+'</strong><span></span>'+
                (u?square('cancel','Deselect','close'):'')+'</div><div class="ar-desc"></div><div class="ar-actions">'+actions+'</div>';
            lastDeck=deckKey;
        }
        $('.ar-name span').textContent=detail;
        $('.ar-desc').textContent=sub;
        if(page&&u){
            const items=page==='train'?kind.train:kind.build;
            const key=[page,k,items?.join('-')].join('|');
            if(items&&palette.dataset.key!==key){
                palette.dataset.key=key;
                palette.innerHTML='<div class="ar-name"><strong>'+(page==='train'?'Train units':'Construction')+'</strong>'+
                    square('back','Back','close')+'</div><div class="ar-options">'+items.map(i=>{
                        const t=info(i),title=escape(t.name);
                        let option='<button type="button" data-op="choose-'+i+'" title="'+escape(t.hint)+'">'+
                            '<b>'+title+'</b><span>'+Math.ceil(t.cost)+' metal · '+baseTime(t.seconds)+
                            (t.supply?' · +'+t.supply+' P':t.power?' · '+t.power+' P':'')+'</span></button>';
                        if(page==='train'&&((k===19&&i===9)||(k===18&&i===48))){
                            // The host's default load carries equal numbers of tanks and flak trucks.
                            const perType=i===9?2:4;
                            const total=key=>t[key]+perType*(info(1)[key]+info(2)[key]);
                            option+='<button type="button" data-op="loaded-'+i+'"><b>Loaded '+(i===9?'dropship':'carrier')+
                                '</b><span>'+perType+' tanks + '+perType+' flak trucks</span><span>'+total('cost')+' metal · '+baseTime(total('seconds'))+' · '+total('power')+' P</span></button>';
                        }
                        return option;
                    }).join('')+'</div>';
                palette.scrollTop=0;
            }
        }
        palette.hidden=!page||!u;
        deck.hidden=!palette.hidden;
    }
    function showHelp(){
        const popup=$('.ar-help');
        popup.hidden=!popup.hidden;
        if(popup.hidden)return;
        popup.innerHTML='<div class="ar-name"><strong>'+escape(map.name)+'</strong>'+square('help','Close guide','close')+'</div>'+
        '<p>Each outpost earns 1 point per second. Hold all '+state.posts.length+' to double your rate. Highest score after '+state.limit/60+' minutes wins.'+(state.goal?' Reach '+state.goal+' points to win early.':'')+' Air units cannot capture.</p>'+
        '<p><b>Start with HQ</b> · Train a Hover engineer. Select the engineer and build extractors on gold diamonds, reactors for power, then factories to produce your army.</p>'+
        '<p><b>Orders</b> · Select troops, then tap ground or a visible enemy. Double-tap a troop to group that type. Use the dashed square or Shift-drag to select a squad. Cycle Balanced, Defense and Attack.</p>'+
        '<p><b>Production</b> · Tap repeatedly to queue. Shift-click trains five at once. Gold circles mark planned builds. Upgrade buildings and units with metal.</p>'+
        '<p><b>Follow (F)</b> · Select escorts, press Follow and tap a friendly mobile leader. The leader keeps its orders. Right-click also follows, except when boarding a transport. Stop or issue a move order to detach.</p>'+
        '<p><b>Patrol (P)</b> · Tap a destination to travel back and forth. Hold (G) sends units to stand guard. Choose a loaded dropship or carrier when training, then tap dry land to unload.</p>'+
        '<p><b>Map</b> · Drag to pan, pinch or scroll to zoom. Tap the minimap to travel. H finds your HQ, E cycles engineers, M toggles the overview and Esc cancels.</p>';
    }
    function invoke(op,batch=false){
        if(!initialized)return;
        const u=list()[0];
        if(op==='help'){showHelp();return;}
        if(op==='review'){$('.ar-finish').hidden=true;return;}
        if(op==='leave'){ctx.leave();return;}
        if(op==='zoomin'||op==='zoomout'){zoomAt(W/2,H/2,op==='zoomin'?1.5:.667);return;}
        if(op==='fit'){
            if(overview){
                if(previous)Object.assign(cam,previous);
                else focus(u||own()[0]||cam);
                overview=false;
            }else{previous={...cam};fitAll();}
            return;
        }
        if(op==='hq'){setFocus(own().filter(a=>a.k===14));return;}
        if(op==='engineer'){
            const workers=own().filter(a=>a.k===12);
            if(!workers.length){tell('Train a Hover engineer at your HQ.');invoke('hq');return;}
            setFocus([workers[(workers.indexOf(u)+1)%workers.length]]);return;
        }
        if(op==='box'){box=!box;pending=null;targetMode='';page='';if(box)tell('Drag around units to select them.');}
        if(op==='cancel'){choose(pending!==null||targetMode?list():[]);return;}
        if(op==='back')page='';
        if(op==='army'||op==='idle'){
            const squad=own().filter(a=>!building(a.k)&&(op==='idle'?a.idle:a.k!==12));
            if(!squad.length)tell(op==='idle'?'No idle units.':'Train troops at a factory first.');
            else choose(squad);
            return;
        }
        if(u){
            if(op==='build'||op==='train'){page=op;box=false;targetMode='';pending=null;}
            if(['follow','hold','patrol'].includes(op)&&!building(u.k)){
                targetMode=targetMode===op?'':op;pending=null;box=false;page='';
            }
            if(op==='leader'){
                const leader=unitsById.get(list().find(a=>a.follow)?.follow);
                if(leader)setFocus([leader]);
                return;
            }
            if(op.startsWith('choose-')||op.startsWith('loaded-')){
                const kind=Number(op.slice(7));
                if(page==='build'){pending=kind;page='';}
                else if(page==='train')order(op.startsWith('loaded-')?'loaded':'train',u.id,kind,batch?5:1).then(ok=>{if(ok)tell(info(kind).name+' queued.');});
            }
            if(op==='upgrade')order(op,u.id);
            if(op==='remove')order('cancel',u.id);
            if(op==='stop')order('stop',...selected);
            if(op==='type')choose(own().filter(a=>a.k===u.k));
            if(op==='stance')order('stance',((u.stance||0)+1)%3,...selected);
        }
        refresh();
    }
    on(wrap,'click',e=>{
        const b=e.target.closest('button[data-op]');
        if(b)invoke(b.dataset.op,e.shiftKey);
    });
    on(window,'keydown',e=>{
        if(!initialized||document.querySelector('dialog[open]')||e.metaKey||e.ctrlKey||e.altKey||e.target.closest?.('input,textarea,[contenteditable]'))return;
        if(e.key==='Escape'){
            if(!$('.ar-help').hidden)showHelp();
            else if(page||box||targetMode||pending!==null){choose(list());}
            else choose([]);
            return;
        }
        const key=({h:'hq',e:'engineer',m:'fit',i:'idle',b:'build',t:'train',f:'follow',p:'patrol',g:'hold','+':'zoomin','-':'zoomout'})[e.key.toLowerCase()];
        if(key&&(!['build','train'].includes(key)||info(list()[0]?.k)?.[key]?.length))invoke(key);
    });

    function circle(x,y,r,fill,stroke,width=1,aspect=1){
        p.beginPath();p.ellipse(x,y,r,r*aspect,0,0,tau);
        if(fill){p.fillStyle=fill;p.fill();}
        if(stroke){p.lineWidth=width;p.strokeStyle=stroke;p.stroke();}
    }
    function line(x,y,x2,y2,color,width=1){
        p.beginPath();p.moveTo(x,y);p.lineTo(x2,y2);p.lineWidth=width;p.strokeStyle=color;p.stroke();
    }
    function glyph(x,y,side,k,size,selected){
        const color=colors[side]||gold;
        p.save();p.translate(x,y);
        if(!building(k)&&k!==12)p.rotate(Math.PI/4);
        const r=size*.5;
        p.lineWidth=1.6;p.fillStyle='#081922';p.strokeStyle=selected?'#ffdc7e':color;
        p.fillRect(-r,-r,size,size);p.strokeRect(-r,-r,size,size);
        if(k===12){
            line(-r*.64,0,r*.64,0,color,2);
            line(0,-r*.64,0,r*.64,color,2);
        }else{p.fillStyle=color;p.fillRect(-r*.55,-r*.55,size*.55,size*.55);}
        p.restore();
    }
    function renderModel(x,y,u,q,selected=false){
        const t=info(u.k),size=t.size||1,color=colors[u.side]||gold;
        const radius=Math.max(5,size*q*1.38);
        if(q<6||!roster){
            if(selected)circle(x,y,Math.max(9,radius),null,'#ffdc7e',1.5);
            glyph(x,y,u.side,u.k,clamp(radius*.9,8,u.k===14?25:12),selected);
            return;
        }
        const air=t.domain===2, art=roster(model(u),u.face||0,u.side);
        const s=q*(u.k>=40?clamp(t.size/1.58,.78,2.7):1);
        const lift=air?Math.min(q*.72,22):0;
        circle(x+radius*.21+lift*.6,y+radius*.23+lift*.5,radius*1.05,'#091d2362',null,0,.63);
        if(selected)circle(x,y,radius*1.04,'#ffe68928','#ffe197',1.8,pitch);
        if(u.progress<1){p.globalAlpha=.46+u.progress*.44;}
        p.drawImage(art.icon,x+art.x*s,y+art.y*s-lift,art.w*s,art.h*s);
        p.globalAlpha=1;
        const ybar=y+radius*.86+3, w=clamp(radius*1.4,21,70);
        p.fillStyle='#0b1c21';p.fillRect(x-w*.5-1,ybar,w+2,5);
        p.fillStyle=u.hp<u.maxHp*.36?'#ff805b':color;
        p.fillRect(x-w*.5,ybar+1,w*clamp(u.hp/u.maxHp,0,1),3);
        if(u.progress<1||u.queue?.length){
            p.fillStyle='#06141d';p.fillRect(x-w*.5-1,ybar+5,w+2,4);
            p.fillStyle=gold;p.fillRect(x-w*.5,ybar+5,w*clamp(u.progress<1?u.progress:u.work,0,1),3);
        }
        if(u.tier>1){
            for(let k=0;k<u.tier;k++){p.fillStyle=gold;p.fillRect(x+w*.5+3+4*k,ybar,2,5);}
        }
    }
    function drawMini(){
        if(miniView&&miniView.state===state&&miniView.x===cam.x&&miniView.z===cam.z&&
           miniView.zoom===cam.zoom&&miniView.w===W&&miniView.h===H)return;
        miniView={state,x:cam.x,z:cam.z,zoom:cam.zoom,w:W,h:H};
        const w=mini.width,h=mini.height,a=w/map.width;
        m.drawImage(bitmap,0,0,w,h);m.fillStyle='#071b2666';m.fillRect(0,0,w,h);
        for(const post of state.posts){
            m.beginPath();m.arc(post.x*a,post.z*a,6,0,tau);m.fillStyle='#081c22';m.fill();
            m.lineWidth=2;m.strokeStyle=colors[post.owner]||gold;m.stroke();
        }
        for(const u of state.units){
            m.fillStyle=colors[u.side]||gold;
            const r=u.k===14?5:2.6;
            m.fillRect(u.x*a-r,u.z*a-r,r*2,r*2);
        }
        const left=toWorld(0,0),right=toWorld(W,H);
        m.strokeStyle='#fff6cb';m.lineWidth=2;
        m.strokeRect(left.x*a,left.z*a,(right.x-left.x)*a,(right.z-left.z)*a);
    }
    const waterLines=Array.from({length:80},(_,i)=>[Math.random(),Math.random(),i*.62]);
    const framePeriod=1000/60;
    function draw(now){
        if(closed)return;
        frame=requestAnimationFrame(draw);
        // Preserve fractional frame time on high-refresh displays. Reset the
        // clock after a long stall instead of trying to catch up.
        if(now-lastFrame<framePeriod-.5)return;
        lastFrame=now-lastFrame>2*framePeriod?now:lastFrame+framePeriod;
        const q=cam.zoom, x0=sx(0),y0=sy(0);
        p.fillStyle='#081920';p.fillRect(0,0,W,H);
        p.drawImage(bitmap,x0,y0,map.width*q,map.height*q*pitch);
        if(x0>=0||y0>=0||sx(map.width)<W||sy(map.height)<H){
            p.lineWidth=1;p.strokeStyle='#83c3bb75';p.strokeRect(x0,y0,map.width*q,map.height*q*pitch);
        }
        const onScreen=(x,y,r)=>x>=-r&&y>=-r&&x<W+r&&y<H+r;
        if(q>13){
            const a=toWorld(0,0),b=toWorld(W,H);
            for(let i=firstRow(ground,Math.floor(a.z));i<ground.length;i++){
                const {x,z}=ground[i];
                if(Math.floor(z)>b.z)break;
                if(z>b.z||z<a.z||x<a.x||x>b.x)continue;
                const u=sx(x),v=sy(z),sz=q*.072;
                line(u-sz,v,u+sz,v+sz*.25,'#22321144',1.5);
                line(u,v,u-sz,v-sz*1.6,'#e7edb655',1);
                line(u,v,u+sz,v-sz,'#eff1ce44',1.3);
            }
        }
        drawScenery(q,x0,y0,onScreen);
        if(q>7)for(const [u,v,phase] of waterLines){
            const x=u*W,y=v*H;
            if(terrainAt(toWorld(x,y))!=='Sea')continue;
            const wave=Math.sin(now*.0018+phase);if(wave<0)continue;
            line(x-wave*q*.27,y,x+wave*q*.33,y,'#cdfbff44',1.4);
        }
        for(const [x,z] of map.ores){
            const px=sx(x),py=sy(z);
            if(!onScreen(px,py,60))continue;
            const r=clamp(q*.49,3,15);
            if(pending===15)circle(px,py,r+9+2*Math.sin(now*.005),gold+'39',gold,2);
            if(roster&&q>=8){
                const tile=roster(32,0,4);
                p.drawImage(tile.icon,px+tile.x*q,py+tile.y*q,tile.w*q,tile.h*q);
            }
            p.save();p.translate(px,py);p.rotate(Math.PI/4);
            p.fillStyle='#493b1c';p.strokeStyle=gold;p.lineWidth=1.7;
            p.fillRect(-r*.7,-r*.7,r*1.4,r*1.4);
            p.strokeRect(-r*.7,-r*.7,r*1.4,r*1.4);p.fillStyle=gold;p.fillRect(-r*.34,-r*.34,r*.68,r*.68);
            p.restore();
        }
        state.posts.forEach((post,i)=>{
            const x=sx(post.x),y=sy(post.z), radius=q*9,color=colors[post.owner]||gold;
            if(!onScreen(x,y,radius+22))return;
            if(q>2)circle(x,y,radius,color+'1e',color+'aa',1.35,pitch);
            const r=clamp(q*2.2,10,18);
            circle(x,y,r,'#10262e',post.contested?'#fff':color,1.8);
            if(post.progress>0&&post.progress<1){
                p.beginPath();p.arc(x,y,r+3,-tau/4,tau*post.progress-tau/4);
                p.lineWidth=3;p.strokeStyle=colors[post.captor]||gold;p.stroke();
            }
            p.fillStyle=color;p.font='bold '+Math.round(r*1.18)+'px sans-serif';p.textAlign='center';p.textBaseline='middle';
            p.fillText(letter(i),x,y+1);
        });
        const alpha=clamp((now-received)/frameGap,0,1);
        const visible=[];
        for(const u of state.units){
            const old=prior.get(u.id)||u;
            const x=sx(old.x+(u.x-old.x)*alpha),y=sy(old.z+(u.z-old.z)*alpha);
            if(!onScreen(x,y,q*(info(u.k).size+2)*2.5))continue;
            visible.push({x,y,u});
        }
        const selection=new Set(selected);
        for(const [wx,wz] of state.pings||[]){
            const x=sx(wx),y=sy(wz);
            circle(x,y,5,'#431e1e','#ffaf8b',1.5);
            circle(x,y,10+4*Math.sin(now*.006),null,'#ffaf8b9c',1);
        }
        const leaders=new Set();
        p.setLineDash([5,5]);
        for(const {x,y,u} of visible){
            if(targetMode==='follow'&&u.side===seat&&!building(u.k))circle(x,y,Math.max(12,q*info(u.k).size*1.7),null,'#8cffe1',2,pitch);
            if(!u.follow||!(selection.has(u.id)||selection.has(u.follow)))continue;
            const leader=unitsById.get(u.follow);
            if(!leader)continue;
            leaders.add(leader.id);
            line(x,y,sx(leader.x),sy(leader.z),'#a6ffed',1.8);
        }
        p.setLineDash([]);
        for(const [k,wx,wz] of state.plans||[]){
            const x=sx(wx),y=sy(wz);
            if(!onScreen(x,y,q*6))continue;
            p.globalAlpha=.52;
            if(roster){
                const ghost=roster(k,0,seat);
                p.drawImage(ghost.icon,x+ghost.x*q,y+ghost.y*q,ghost.w*q,ghost.h*q);
            }
            p.globalAlpha=1;
            circle(x,y,Math.max(6,info(k).size*q*1.4),'#f7c26a25',gold,1.5,pitch);
        }
        visible.sort((a,b)=>a.y-b.y);
        for(const {x,y,u} of visible){
            if(selection.size===1&&selection.has(u.id)){
                const r=info(u.k).range;
                if(r&&r*q<W+H){
                    p.setLineDash([4,7]);circle(x,y,q*r,null,'#f9edb380',1,pitch);p.setLineDash([]);
                }
            }
            renderModel(x,y,u,q,selection.has(u.id));
            if(leaders.has(u.id)){
                const top=y-Math.max(14,info(u.k).size*q*1.5)-(info(u.k).domain===2?Math.min(q*.72,22):0);
                circle(x,top,9,'#08191d','#a6ffed',1.4);
                line(x-4,top+2,x,top-3,'#a6ffed',2);line(x,top-3,x+4,top+2,'#a6ffed',2);
            }
        }
        for(const [a,b,c,d,side] of state.shots||[]){
            const x=sx(a),y=sy(b),endX=sx(c),endY=sy(d),color=colors[side]||gold;
            line(x,y,endX,endY,color+'55',4);line(x,y,endX,endY,'#ffeebe',1.4);
            circle(endX,endY,3+Math.random()*3,'#ffe3a4');
        }
        if(drag?.held&&drag.box){
            p.fillStyle='#65eed22b';p.strokeStyle='#78f5d4';p.lineWidth=1.4;
            p.fillRect(drag.x,drag.y,pointer.x-drag.x,pointer.y-drag.y);
            p.strokeRect(drag.x,drag.y,pointer.x-drag.x,pointer.y-drag.y);
        }
        if(ping&&now-ping.start<900){
            const t=(now-ping.start)/900;
            p.globalAlpha=1-t;circle(sx(ping.x),sy(ping.z),10+25*t,null,ping.attack?'#ff7659':gold,2,pitch);p.globalAlpha=1;
        }
        if(pending!==null&&pointer&&!drag){
            const at=snap(toWorld(pointer.x,pointer.y)),x=sx(at.x),y=sy(at.z),t=info(pending);
            const w=(t.fw||t.size)*q,h=(t.fh||t.size)*q*pitch;
            p.fillStyle='#8cffda42';p.strokeStyle='#8cffda';p.fillRect(x-w,y-h,2*w,2*h);p.strokeRect(x-w,y-h,2*w,2*h);
            if(roster){
                const preview=roster(pending,0,seat);
                p.globalAlpha=.68;p.drawImage(preview.icon,x+preview.x*q,y+preview.y*q,preview.w*q,preview.h*q);p.globalAlpha=1;
            }
        }
        drawMini();
    }
    return { update,destroy(){closed=true;cancelAnimationFrame(frame);handlers.abort();observer.disconnect();deckSize.disconnect();wrap.remove();} };
}
