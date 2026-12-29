import {atlas, colors, nations, terrain, goods, works, troops} from './empires-map.js'

// All dynamic labels (including player names) go through textContent.
const paths = {
  crown:'M3 6l5 4 4-7 4 7 5-4-2 11H5z M6 20h12',
  coin:'M12 2a10 10 0 1 0 0 20 10 10 0 1 0 0-20 M12 7l4 5-4 5-4-5z',
  ore:'M2 15l4-8 9-4 6 5 1 8-10 5z M6 7l7 3 8-2m-8 2l-1 11',
  research:'M8 3h8m-6 0v7l-6 9q-1 2 2 2h12q3 0 2-2l-6-9V3M8 14h8',
  culture:'M2 9l10-6 10 6z M6 12v6m6-6v6m6-6v6M3 21h18',
  orders:'M6 21V3m0 1q4-3 8 0t7 0v10q-3 3-7 0t-8 0',
  cities:'M2 21V7l3 2 3-2v5h8V7l3 2 3-2v14H2M9 10V5l3-3 3 3v5m-5 11v-5h4v5',
  units:'M12 2L3 6v6q1 6 9 10 8-4 9-10V6z M12 2v19',
  menu:'M4 6h16M4 12h16M4 18h16',
  close:'M6 6l12 12M6 18L18 6',
  back:'M20 12H4m7-7l-7 7 7 7',
  next:'M4 12h16m-7-7l7 7-7 7',
  plus:'M5 12h14M12 5v14',minus:'M5 12h14',
  map:'M2 5l7-2 6 3 7-2v15l-7 2-6-3-7 2zM9 3v15M15 6v15',
  focus:'M10 5L2 12l8 7m4-14l8 7-8 7 M12 10v4',
  guide:'M12 3a9 9 0 1 0 .01 0m-3 6a3 3 0 1 1 5 2l-2 2m0 3v.3',
  wait:'M5 3h14M5 21h14M7 3v4l10 10v4M17 3v4L7 17v4',
  check:'M4 12l5 5L20 6',
  lock:'M5 10h14v11H5zM8 10V7a4 4 0 0 1 8 0v3M12 15v2'
}
function icon(id){
  return '<svg viewBox="0 0 24 24" aria-hidden="true" width="19" height="19" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" fill="none"><path d="'+paths[id]+'"/></svg>'
}
function make(tag, cls, label){
  const el=document.createElement(tag)
  if(cls)el.className=cls
  if(label!==undefined)el.textContent=label
  return el
}
function button(action,label,graphic,cls=''){
  const b=make('button',cls)
  b.type='button';b.dataset.action=action
  if(graphic)b.innerHTML=icon(graphic)
  if(label)b.append(make('span','',label))
  return b
}
function tool(action,label,graphic){
  const b=button(action,null,graphic)
  b.title=label;b.setAttribute('aria-label',label)
  return b
}
const order=(op,a=0,b=0,c=0,d=0,e=0)=>({op,a,b,c,d,e})
const queues=['build','train','study']
const sticky=[...queues,'policy','diplomacy']

export function mount(root, ctx){
  const el=make('section','empires')
  root.append(el)
  el.style.setProperty('--team',colors[ctx.seat])
  el.innerHTML=`
    <div class="emp-head">
      <div class="emp-banner">${icon('crown')}<div><small>Nation</small><strong></strong></div></div>
      <div class="emp-stats" aria-label="Resources"></div>
      <div class="emp-turn"><div><small></small><strong aria-live="polite"></strong></div></div>
    </div>
    <div class="emp-viewport">
      <canvas aria-label="Campaign map. Tap to select a hex. Drag to pan. Pinch or scroll to zoom." tabindex="0"></canvas>
      <div class="emp-tools" aria-label="Map navigation"></div>
      <aside class="emp-sheet" hidden aria-label="Campaign orders">
        <header></header>
        <div class="emp-body"><div class="emp-detail"></div><div class="emp-tabs"></div><div class="emp-list"></div></div>
      </aside>
    </div>
    <div class="emp-foot">
      <div class="emp-choice"><strong></strong><span></span></div>
      <div class="emp-options"></div>
      <div class="emp-nav" aria-label="Campaign"></div>
    </div>`
  const $=s=>el.querySelector('.emp-'+s)
  const nav=$('nav'), tools=$('tools'), sheet=$('sheet'), list=$('list'), tabs=$('tabs')
  const menuTitle=sheet.querySelector('header'), options=$('options')
  const turnButton=button('end','End turn','next','emp-primary')
  $('turn').append(turnButton)
  nav.append(button('cities','Cities','cities'),button('units','Units','units'),
    button('study','Research','research'),button('council','Council','menu'))
  tools.append(tool('home','Center on capital (H)','cities'),tool('atlas','World map (M)','map'),
    tool('plus','Zoom in (+)','plus'),tool('minus','Zoom out (−)','minus'),tool('help','Field guide (?)','guide'))
  const map=atlas(el.querySelector('canvas'),pick,cancel)
  const tiles=new Map()
  let state=null, selected=-1, pending=null, busy=false, dead=false, stack=[], current=null, section=''
  let lastTurn='', ending=false
  const myTurn=()=>!!state&&state.active===ctx.seat&&state.winner<0&&!state.eliminated
  const valid=()=>!dead&&!busy&&state
  const seatLabel=seat=>ctx.players[seat]?.name||('Player '+(seat+1))

  function stats(){
    $('banner strong').textContent=state.nation
    const res=$('stats')
    const stat=(key,name,value,bonus)=>{
      const v=make('div','emp-stat emp-'+key);v.title=name
      v.innerHTML=icon(key)
      const s=make('div')
      s.append(make('small','',name),make('b','',value))
      if(bonus!=null)s.append(make('em',bonus<0?'emp-loss':'',bonus>=0?'+'+bonus:bonus))
      v.append(s);return v
    }
    res.replaceChildren(stat('coin','Credits',state.money,state.income),stat('ore','Ore',state.ore),
      stat('research','Science','+'+state.science),stat('culture','Culture',state.culture),stat('orders','Orders',state.ap))
    $('turn small').textContent='Round '+state.round+' / '+(state.roundLimit??120)
    const active=myTurn()
    $('turn strong').textContent=state.winner>=0?'Campaign over':state.eliminated?'Eliminated':
      active?'Your turn':seatLabel(state.active)+'’s turn'
    turnButton.innerHTML=icon(active?'next':state.winner>=0?'crown':'wait')
    turnButton.append(make('span','',active?'End turn':state.winner>=0?'Result':'Waiting'))
    turnButton.dataset.action=state.winner>=0?'result':'end'
    turnButton.disabled=(!active||busy)&&state.winner<0
    for(const b of nav.querySelectorAll('button'))b.disabled=!active&&b.dataset.action!=='council'
    nav.querySelector('[data-action="study"]').title='Researching '+state.research
  }
  function context(){
    const t=tiles.get(selected),active=myTurn()
    const title=$('choice strong'), sub=$('choice span')
    el.classList.toggle('emp-target',!!pending)
    options.replaceChildren()
    if(pending){
      title.textContent=pending.label;sub.textContent='Choose a target hex'
      options.append(button('cancel','Cancel','close'));return
    }
    if(!t){
      title.textContent=state.nation;sub.textContent='Select a known tile'
      return
    }
    const detail=[],side=t.camp>=0?t.camp:t.owner
    title.textContent=t.name||terrain[t.terrain]
    if(t.pop)detail.push('Pop. '+t.pop)
    if(t.army)detail.push(t.army+' '+(troops[t.kind]||'troops'))
    if(t.workers)detail.push(t.workers+' worker'+(t.workers===1?'':'s'))
    if(t.settlers)detail.push(t.settlers+' settler'+(t.settlers===1?'':'s'))
    if(t.ship>=0)detail.push(nations[t.ship]+' ship')
    if(t.improvement)detail.push(works[t.improvement])
    if(t.road&&t.improvement!==4)detail.push('Road')
    if(t.resource)detail.push(goods[t.resource])
    if(side>=0&&side!==ctx.seat)detail.unshift(nations[side])
    if(!t.live)detail.push('Outside sight')
    sub.title=sub.textContent=detail.join(' · ')||(side>=0?nations[side]:'Unclaimed')
    if(!active){
      options.append(button('journal','Journal','orders'))
      return
    }
    if(t.owner===ctx.seat&&t.pop){
      options.append(button('build','Build'),button('train','Train'))
    }else if(side===ctx.seat&&t.army)options.append(button('move','Move'))
    options.append(button('inspect','Orders',null,'emp-active'))
  }
  function focus(i){
    if(!tiles.has(i))return
    selected=i;map.select(i);map.focus(i);context()
  }
  function pick(id){
    if(!valid())return
    if(!sheet.hidden){close();return}
    if(pending){execute({...pending,b:id});return}
    if(!tiles.has(id)){ctx.toast('Uncharted territory. Explore with a scout.');return}
    if(selected===id&&myTurn()){open('inspect',id);return}
    selected=id;map.select(id);context()
  }
  function close(){
    stack=[];current=null;sheet.hidden=true
    el.classList.remove('emp-open')
  }
  function cancel(){
    if(busy)return
    if(pending){pending=null;context()}
    close()
  }
  function back(){
    if(stack.length>1){stack.pop();show(stack.at(-1))}
    else cancel()
  }
  function target(it){
    close();pending=it;context()
  }
  function row(title,detail,fn,locked=false){
    const b=make(fn?'button':'div','emp-row')
    const desc=make('div')
    desc.append(make('strong','',title))
    if(detail)desc.append(make('span','',detail))
    b.append(desc)
    if(fn){
      const chev=make('i')
      chev.innerHTML=icon(locked?'lock':'next')
      b.append(chev);b.type='button';b.disabled=locked
      if(!locked)b.onclick=()=>{if(valid())fn()}
    }
    list.append(b)
    return b
  }
  function page(title,detail=''){
    menuTitle.replaceChildren()
    if(stack.length>1)menuTitle.append(tool('back','Previous menu','back'))
    menuTitle.append(make('h2','',title),tool('close','Close panel','close'))
    $('detail').textContent=detail
    tabs.replaceChildren();list.replaceChildren()
    sheet.hidden=false;el.classList.add('emp-open')
    $('body').scrollTop=0
  }
  function choices(menu){
    page(menu.title,menu.detail)
    const groups=[...new Set(menu.items.map(v=>v.section).filter(Boolean))]
    if(!groups.includes(section))section=groups[0]
    if(groups.length>1)for(const label of groups){
      const b=button('group',label,null,label===section?'emp-active':'')
      b.onclick=()=>{if(valid()){section=label;choices(menu)}}
      tabs.append(b)
    }
    let locked=false
    for(const item of menu.items){
      if(item.section&&item.section!==section)continue
      if(queues.includes(current.op)&&item.disabled&&!locked){
        list.append(make('small','emp-rule','Requirements'));locked=true
      }
      const fn=item.op?()=>choose(item):null
      const b=row(item.label,item.detail,fn,item.disabled)
      if(['cancel','cancelTech'].includes(item.op)){
        b.classList.add('emp-queued');b.querySelector('i').innerHTML=icon('close')
      }
    }
    if(!list.childElementCount)row('No available orders','')
  }
  function ask(title,question,yes){
    pending=null;context()
    stack.push({op:'confirm'})
    page(title,question)
    row('Confirm','',()=>{stack.pop();yes()}).classList.add('emp-active')
    row('Cancel','',back)
  }
  function choose(item){
    if(!myTurn())return
    if(item.op==='@focus'){close();focus(item.a);return}
    if(item.op.startsWith('@')){
      if(item.op==='@inspect')focus(item.a)
      open(item.op.slice(1),item.a);return
    }
    if(item.target){target(item);return}
    if(item.confirm)ask(item.label,item.confirm,()=>execute({...item,e:1}))
    else execute(item)
  }
  async function send(it){
    busy=true;el.setAttribute('aria-busy','true')
    turnButton.disabled=true
    try{
      return await ctx.send(it.op,it.a??0,it.b??0,it.c??0,it.d??0,it.e??0)
    }finally{
      busy=false;el.removeAttribute('aria-busy')
      turnButton.disabled=!myTurn()&&state.winner<0
    }
  }
  async function execute(it){
    if(!valid()||!myTurn())return
    try{
      const result=await send(it)
      if(dead)return
      if(result.confirm){
        ask('Confirm order',result.confirm,()=>execute({...it,e:1}));return
      }
      pending=null
      if(result.focus>=0){
        selected=result.focus;map.select(selected);map.focus(selected)
      }
      if(result.message&&it.op!=='end')ctx.toast(result.message)
      if(ending)return
      if(current&&sticky.includes(current.op)&&myTurn())show(current)
      else close()
      context()
    }catch(e){
      if(!dead){
        ctx.toast(e.message)
        if(!sheet.hidden&&current)show(current)
        else close()
      }
    }
  }
  function open(op,i=0){
    if(!valid())return
    const it=order(op,i)
    stack.push(it);show(it)
  }
  async function show(it){
    if(!it){close();return}
    section='';current=it
    switch(it.op){
      case 'council':
        page('Council',state.nation+'  /  '+state.culture+' culture  /  Researching '+state.research)
        if(myTurn()){
          row('Relations','First contact, trade, peace and war',()=>open('diplomacy'))
          row('Domestic policy','Choose a government, faith, taxes and war footing',()=>open('policy'))
          row('Paths to victory','Five ways to win and standings',()=>open('victory'))
        }else row('Waiting for your turn','You can still survey the map and read your journal.')
        row('Journal','Reports from your empire',()=>open('journal'))
        row('Field guide','Learn the controls and your first moves',()=>open('help'))
        return
      case 'result':
        page(state.winner>=0?'Campaign complete':'Eliminated',state.result||'Your last city fell.')
        row('Read the journal','Review events from your campaign',()=>open('journal'))
        row('View the map','',close)
        row(ctx.practice?'Back to lobby':'Leave room','',()=>ctx.leave())
        return
      case 'journal':
        page('Journal','Most recent reports first')
        for(const line of state.log){
          const parts=line.match(/^(\d+)\s+(.*)$/)
          if(parts)row('Round '+parts[1],parts[2]);else row(line,'')
        }
        return
      case 'help':
        page('Field guide','Explore, expand and pursue a victory by round '+(state.roundLimit??120)+'.')
        row('Your first turn','Queue a building at your capital. Open Research and pick a technology, then select a scout and move it toward the fog.')
        row('Cities and workers','Build and Train share five slots. Select Orders and Civilians to improve land. Use Cities to automate workers. Only settlers found cities.')
        row('Explore and fight','Select troops, choose Move, then tap a destination. Orders also offers special skills. Attacks are resolved with your formation, training and terrain.')
        row('Trade and victory','Meet nations by exploring. Open Council for diplomacy, policy, war, the journal and victory progress.')
        row('Taking turns','Only the current player issues orders. Use End turn to hand control to the next nation. Others can explore their own maps while waiting.')
        row('Navigate','Drag to pan. Use the wheel or pinch to zoom. Tap the map icon for a world view. On a keyboard use H for home, M for map, B for building, R for research and Escape to back out.')
        return
    }
    if(!myTurn()){close();return}
    try{
      const result=await send(it)
      if(!dead&&myTurn()&&current===it)choices(result)
    }catch(e){
      if(!dead){close();ctx.toast(e.message)}
    }
  }
  function action(name){
    if(!valid())return
    switch(name){
      case 'close':close();return
      case 'back':back();return
      case 'cancel':cancel();return
      case 'plus':map.zoom(1.35);return
      case 'minus':map.zoom(.74);return
      case 'home':close();focus(state.capital);return
      case 'atlas':close();map.toggle();return
      case 'end':
        if(myTurn()){cancel();execute(order('end'))}
        return
      case 'move':
        if(myTurn())target({...order('move',selected,0,-1),label:'Move or attack'})
        return
      case 'inspect':case 'build':case 'train':
        if(myTurn()){cancel();open(name,selected)}
        return
      case 'study':case 'units':case 'cities':case 'council':case 'help':case 'journal':case 'result':
        cancel();open(name)
    }
  }
  el.addEventListener('click',e=>{
    const name=e.target.closest('button')?.dataset.action
    if(name)action(name)
  })
  function key(e){
    if(document.querySelector('dialog[open]')||e.altKey||e.metaKey||e.ctrlKey||e.target.matches('input, textarea, select')||!valid())return
    const name={h:'home',m:'atlas',r:'study',b:'build','=':'plus','+':'plus','-':'minus','?':'help',escape:'back'}[e.key.toLowerCase()]
    if(!name)return
    if(name==='build'&&(!tiles.get(selected)?.pop||!myTurn()))return
    e.preventDefault();action(name)
  }
  window.addEventListener('keydown',key)
  return {
    update(s){
      if(dead||!s)return
      const first=!state, changed=lastTurn!==s.round+'-'+s.active
      const complete=s.winner>=0&&(!state||state.winner<0)
      state=s;lastTurn=s.round+'-'+s.active
      tiles.clear()
      for(const tile of s.tiles)tiles.set(tile.i,tile)
      if(!tiles.has(selected))selected=s.capital>=0?s.capital:s.tiles[0]?.i??-1
      if(changed){pending=null;close()}
      stats();context();map.update(state,selected,tiles)
      if(complete||(!ending&&s.eliminated)){
        ending=true;pending=null;close()
        stack.push(order('result'));show(stack[0])
      }else if(!first&&changed&&myTurn())ctx.toast('Your turn · Round '+s.round)
    },
    destroy(){
      dead=true;window.removeEventListener('keydown',key);map.destroy();el.remove()
    }
  }
}
