import {paint} from './covers.js';
const cloud=window.abnerOnline;

const $=q=>document.querySelector(q);
const maps={
  abner:['Rust Badlands','Verdant Delta','Compass Lake','Ember Rifts','Orchid Basin','White Narrows','Mirror Salt','Crown Marsh','Whale Sound','Crescent Shelf','Foundry Locks','Starfall'],
  empires:['Classic · 19 × 13','Large · 31 × 21','Vast · 47 × 31','Grand · 72 × 45','Epic · 96 × 61']
};
const climates=['Temperate','Arid','Polar'];
const titles={abner:'Abner',empires:'Empires'};
const colors={abner:['#62ebf4','#ff7964','#cea3ff','#bef480'],empires:['#54e4dd','#ffbf57','#ff7868','#b6a4ff']};
const dialog=$('#modal'),home=$('#home'),wait=$('#waiting'),portal=$('#portal'),match=$('#match'),bar=$('#bar');
let ticket,room,links=[],activeController,board,context,latest,loading,timer,inviteIndex=0;
function toast(message){
  const box=$('#notice');
  clearTimeout(timer);box.textContent=message;box.hidden=false;
  timer=setTimeout(()=>box.hidden=true,3300);
}
const savedName=()=>cloud?.name||localStorage.getItem('abner.name')||'';
const urlCode=()=>location.pathname.split('/')[2];
// Tab storage handles refresh. The host-scoped browser copy lets a closed tab
// resume without putting the player's private key in the shared room link.
const remember=(code,token)=>'abner.seat.'+code+'.'+token;
async function findSeats(code){
  const target=$('#returns');
  target.replaceChildren();
  if(cloud){
    try{
      const seat=await cloud.resume();
      if(ticket)return;
      if(seat){
        const login={code:seat.code};
        if(seat.code===code)return connect(login);
        const resume=document.createElement('button');
        resume.className='button outline';
        resume.textContent='Resume '+titles[seat.game]+' · '+seat.code+' →';
        resume.onclick=()=>connect(login);
        target.append(resume);
        if(code)toast('Leave your current room before joining another.');
      }else if(code)enter(null,code);
    }catch(e){toast(e.message);}
    return;
  }
  const keys=Object.keys(localStorage).filter(k=>/^abner\.seat\.[A-Z2-9]{7}\.[\w-]{32}$/.test(k));
  for(const key of keys){
    const [,,roomCode,token]=key.split('.');
    if(ticket)return;
    if(code&&code!==roomCode)continue;
    const data={code:roomCode,token};
    try{
      const info=await post('status',data);
      if(ticket)return;
      if(info.online)continue;
      const resume=document.createElement('button');
      resume.className='button outline';
      resume.textContent='Resume '+titles[info.game]+' as '+info.name+' · '+roomCode+' →';
      resume.onclick=()=>{dialog.close();connect(data);};
      target.append(resume);
    }catch(e){
      if(/Room not found|seat is unavailable/.test(e.message))localStorage.removeItem(key);
    }
  }
  if(code&&!ticket&&!target.childElementCount)enter(null,code);
}
async function post(action,data={},signal){
  if(cloud)return cloud.post(action,{...data,...ticket});
  const res=await fetch('/api/'+action,{method:'POST',headers:{'Content-Type':'application/json'},
    body:JSON.stringify({...data,...ticket}),signal:signal||AbortSignal.timeout(20000)});
  if(action==='watch'&&res.ok)return res;
  const value=await res.json();
  if(value.error)throw new Error(value.error);
  return value;
}
function display(title,body){
  dialog.innerHTML='<button type="button" class="x" aria-label="Close">×</button><h2>'+title+'</h2>'+body;
  dialog.querySelector('.x').onclick=()=>dialog.close();
  if(!dialog.open)dialog.showModal();
}
function options(items){return items.map((text,i)=>'<option value="'+i+'">'+text+'</option>').join('');}
function enter(game,code=''){
  const setup=game?
    '<label>Seats<select name="slots"><option value="2">2 players</option><option value="3">3 players</option><option value="4">4 players</option></select></label>'+
    '<label>'+(game==='abner'?'Battlefield':'World size')+'<select name="map">'+options(maps[game])+'</select></label>'+
    (game==='empires'?'<label>Climate<select name="climate">'+options(climates)+'</select></label>':'')+
    (cloud?'<label>Opponents<select name="opponents"><option value="friends">Human players only</option><option value="open">Fill open seats with AI</option></select></label>':
    '<p>Invite friends before you start. The computer takes any open seats when you begin.</p>'):
    '<label>Room code<input name="code" placeholder="7 letters or numbers" maxlength="7" minlength="7" required autocapitalize="characters" autocomplete="off"></label>'+
    (cloud?'<p>Enter the seven-character code from your invitation.</p>':'<p>Use the host’s address on the same network. A room code works only on that host.</p>');
  display(game?'Host '+titles[game]:'Join a room','<form><label>Your name<input name="player" autocomplete="nickname" maxlength="20" placeholder="Commander name" required></label>'+setup+
    '<p role="alert" class="err"></p><button class="button primary" type="submit">'+(game?'Create room':'Join room')+' <span>→</span></button></form>');
  const form=dialog.querySelector('form');
  form.player.value=savedName();
  form.player.readOnly=!!cloud;
  if(game==='empires')form.map.value='1';
  if(!game){form.code.value=code;form.code.oninput=()=>form.code.value=form.code.value.toUpperCase().replace(/[^A-Z2-9]/g,'');}
  (!game&&form.player.value&&!code?form.code:form.player).focus();
  form.onsubmit=async e=>{
    e.preventDefault();
    form.querySelector('button').disabled=true;
    try{
      const name=form.player.value.trim();
      const login=await post(game?'create':'join',game?
        {name,game,slots:Number(form.slots.value),map:Number(form.map.value),climate:Number(form.climate?.value||0),
          ...(cloud?{humansOnly:form.opponents.value==='friends'}:{})}:
        {name,code:form.code.value.toUpperCase()});
      if(!cloud)localStorage.setItem('abner.name',name);
      dialog.close();connect(login);
    }catch(e){form.querySelector('.err').textContent=e.message;form.querySelector('button').disabled=false;}
  };
}
function showHelp(){
  if(cloud)return display('Playing online','<p>Host a game, choose two to four seats and share your link. Players sign in, join and choose Ready. Human players only waits for everyone. Choose Fill open seats with AI to start alone or with fewer friends.</p><p><strong>Abner</strong> runs live. Train engineers at HQ and capture outposts. Select escorts, press F and click their leader. Reconnect within three minutes if you lose your signal.</p><p><strong>Empires</strong> saves the world after each order. Use Orders to command troops and End turn to pass play. Return within 24 hours.</p><p>Open your player name to review finished games. Closing a room early ends it without a result.</p>');
  display('Playing together','<p><strong>One PC hosts the room.</strong> Choose a game, set the seats and share the invite link with friends on the same private network. Guests enter a name, then choose Ready. Start to fill remaining seats with computer players.</p><p><strong>Abner</strong> plays in real time. Train a hover engineer at HQ, expand your base, then take outposts. Select escorts, choose Follow and tap a friendly leader.</p><p><strong>Empires</strong> uses alternating turns. Select a city to train forces and queue construction. Open Research, choose technology and send units to explore. End turn passes control.</p><p>Refresh the same tab to reconnect. Keep the host program running. Closing it ends every match.</p>');
}
function invite(){
  const origin=links[inviteIndex]||location.origin;
  return origin+'/room/'+ticket.code;
}
async function copy(){
  const url=invite();
  try{
    if(navigator.clipboard)await navigator.clipboard.writeText(url);
    else{
      const input=document.createElement('textarea');input.value=url;document.body.append(input);input.select();
      const copied=document.execCommand('copy');input.remove();if(!copied)throw Error();
    }
    toast('Invite link copied');
  }catch{display('Invite players','<input class="link" readonly>');dialog.querySelector('input').value=url;dialog.querySelector('input').select();}
}
function lobby(){
  const {settings:s,players,seat}=room;
  if(cloud&&s.game==='abner')cloud.roster().catch(()=>{});
  const host=seat===0,p=players[seat],canStart=(!s.humansOnly||players.length===s.slots)&&players.every((v,i)=>v.online&&(!i||v.ready));
  const ready=p.ready;
  const seats=Array.from({length:s.slots},(_,i)=>{
    const who=players[i];
    return '<div class="seat"><span class="symbol">'+(i+1)+'</span><b></b><small class="'+(who?.online?'ready':'')+'">'+
       (!who?(s.humansOnly?'Waiting for a player':'Computer if open'):!who.online?'Reconnecting':!i?'Host':who.ready?'Ready':'Waiting')+'</small>'+
       (host&&i&&who?'<button type="button" aria-label="Remove player" data-remove="'+i+'">×</button>':'')+'</div>';
  }).join('');
  wait.innerHTML='<div class="room-card"><canvas width="1200" height="724"></canvas><div class="room-inner">'+
    '<div class="room-head"><div><h1>'+titles[s.game]+'</h1><span class="copy">'+maps[s.game][s.map]+(s.game==='empires'?' · '+climates[s.climate]:' · 10 minutes')+'</span></div>'+
    '<div><span class="type">Room code</span><span class="code">'+ticket.code+'</span></div></div>'+
    '<p class="hint">'+(cloud?'Send this link to players anywhere. They’ll sign in to join.':links.length?'Share this invite on your private network.':'This host is local only. Open another browser profile to join on this PC.')+'</p>'+
    '<input readonly aria-label="Invite link" class="link">'+(links.length>1?'<select aria-label="Network address" class="link">'+options(links)+'</select>':'')+
    '<div class="lobby-actions"><button class="button outline" id="invite">Copy invite link</button><span class="copy">'+players.length+' of '+s.slots+' joined</span></div>'+
    '<div class="seats">'+seats+'</div><div class="lobby-actions"><button class="subtle exit">'+(host?'Close room':'Leave room')+'</button>'+
    '<button class="button primary" id="launch">'+(room.phase==='starting'?'Starting…':host?(!canStart?'Waiting for players':players.length<s.slots?'Start with AI':'Start game'):ready?'Not ready':'Ready')+'</button></div></div></div>';
  wait.querySelector('canvas').getContext('2d').drawImage($('.cover[data-game="'+s.game+'"] canvas'),0,0);
  wait.querySelectorAll('.seat b').forEach((v,i)=>v.textContent=players[i]?players[i].name+(seat===i?' (you)':''):'Open seat');
  const link=wait.querySelector('.link');link.value=invite();link.onclick=()=>link.select();
  if(links.length>1){
    const address=wait.querySelector('select');address.value=inviteIndex;
    address.onchange=()=>{inviteIndex=Number(address.value);link.value=invite();};
  }
  $('#invite').onclick=copy;
  wait.querySelectorAll('[data-remove]').forEach(v=>v.onclick=()=>post('remove',{seat:Number(v.dataset.remove)}).catch(e=>toast(e.message)));
  wait.querySelector('.exit').onclick=leave;
  const begin=$('#launch');
  begin.disabled=room.phase!=='lobby'||host&&!canStart;
  begin.onclick=async()=>{
    begin.disabled=true;
    try{await post(host?'start':'ready',{ready:!ready});}
    catch(e){toast(e.message);begin.disabled=false;}
  };
}
function dispose(){
  board?.destroy();board=context=latest=loading=null;
  $('#board').replaceChildren();
}
function disconnect(message){
  activeController?.abort();
  if(ticket&&!cloud){
    sessionStorage.removeItem('abner.room.'+ticket.code);
    localStorage.removeItem(remember(ticket.code,ticket.token));
  }
  ticket=room=null;dispose();dialog.close();history.replaceState({},'','/');
  home.hidden=portal.hidden=false;wait.hidden=match.hidden=true;
  findSeats();
  if(message)toast(message);
}
function leave(){
  if(!room)return;
  const host=room.seat===0,live=room.phase!=='lobby'&&!(cloud&&room.phase==='finished');
  display(host?'Close this room?':live?'Disconnect?':'Leave the room?',
    '<p>'+(host?(cloud?(room.phase==='finished'?'The room will close for everyone. Completed results stay in player records.':'This closes the room for everyone. Unfinished games do not count toward your record.'):'This ends the game for everyone. The match is stored only while the room is running.'):
    live?(cloud?'Sign in again to resume. Live battles wait up to three minutes.':'Play will pause until you return. Use Resume on this browser to reconnect.'):'Your seat will be available again.')+'</p>'+
    '<button id="confirmLeave" class="button primary">'+(host?'Close room':live?'Disconnect':'Leave room')+'</button>');
  $('#confirmLeave').onclick=async()=>{
    dialog.close();
    if(!host&&live){
      activeController.abort();
      sessionStorage.removeItem('abner.room.'+ticket.code);
      location.replace('/');
      return;
    }
    try{await post(host?'close':'leave');}catch(e){toast(e.message);}
    if(ticket)disconnect();
  };
}
function interruption(text){
  $('#interrupted').hidden=!text;$('#interrupted').textContent=text;
}
function HUD(){
  const {settings:{game},players,seat,phase}=room;
  bar.innerHTML='<b>'+titles[game]+'</b><button class="copycode" title="Copy invite link">'+ticket.code+'</button><button class="teams" title="Players"></button>'+
    (seat===0&&phase==='finished'?'<button id="rematch">Rematch</button>':'')+
    '<button class="exit">'+(seat===0?'Close room':'Leave')+'</button>';
  players.forEach((p,i)=>{
    const v=document.createElement('span');
    if(i===seat)v.className='self';
    v.style.setProperty('--color',colors[game][i]);
    v.append(document.createElement('i'),p.name+(i===seat?' (you)':''));
    bar.querySelector('.teams').append(v);
  });
  bar.querySelector('.teams').onclick=()=>{
    display('Players','<div class="lineup"></div>');
    players.forEach((p,i)=>{
      const row=document.createElement('p');
      row.style.color=colors[game][i];
      row.textContent=p.name+(i===seat?' (you)':'')+' · '+(p.eliminated?'Eliminated':p.ai?'Computer':p.online?'Connected':'Reconnecting');
      dialog.querySelector('.lineup').append(row);
    });
  };
  bar.querySelector('.exit').onclick=leave;
  bar.querySelector('.copycode').onclick=copy;
  if($('#rematch'))$('#rematch').onclick=()=>post('reset').catch(e=>toast(e.message));
  interruption(room.paused?'Paused · Waiting for '+players.filter(p=>!p.online&&!p.eliminated).map(p=>p.name).join(', ')+' to reconnect':'');
}

function style(game){
  if(document.getElementById('css-'+game))return Promise.resolve();
  return new Promise((resolve,reject)=>{
    const link=document.createElement('link');
    link.id='css-'+game;link.rel='stylesheet';link.href='/'+game+'.css';
    link.onload=resolve;link.onerror=()=>{link.remove();reject(new Error('Could not load game styles.'));};
    document.head.append(link);
  });
}
async function mount(){
  if(board||loading)return;
  const stamp=loading={},game=room.settings.game;
  try{
    const [{mount}]=await Promise.all([import('/'+game+'.js'),style(game)]);
    if(loading!==stamp)return;
    const current=context={seat:room.seat,players:room.players,toast,leave,
      send:(op,...args)=>{
        if(context!==current)return Promise.reject(Error('Match ended.'));
        return post('order',{op,args,serial:room.serial,round:latest?.round});
      }};
    board=mount($('#board'),context);
    if(latest)board.update(latest);
  }catch(e){
    if(loading===stamp){console.error(e);interruption('Could not open the match. Refresh to reconnect.');}
  }
}
function receive(msg){
  if(msg.type==='ping'){post('ping').catch(()=>{});return;}
  if(msg.type==='replaced'){
    sessionStorage.removeItem('abner.room.'+ticket.code);
    ticket=null;
    return disconnect('This seat is now open in another tab.');
  }
  if(msg.type==='closed')return disconnect(msg.message);
  if(msg.type==='state'&&msg.serial===room?.serial){
    latest=msg.view;
    board?.update(latest);
    return;
  }
  if(msg.type!=='room')return;
  room=msg;
  home.hidden=true;
  const live=room.phase==='running'||room.phase==='finished';
  portal.hidden=wait.hidden=live;match.hidden=!live;
  if(!live){dispose();lobby();return;}
  if(context)context.players=room.players;
  HUD();mount();
}
async function connect(login){
  activeController?.abort();
  ticket=login;
  if(!cloud){
    localStorage.setItem(remember(ticket.code,ticket.token),'1');
    sessionStorage.setItem('abner.room.'+ticket.code,ticket.token);
  }
  history.replaceState({},'','/room/'+ticket.code);
  const controller=activeController=new AbortController(),signal=controller.signal;
  if(cloud)return cloud.watch(ticket.code,signal,receive,interruption);
  while(!signal.aborted){
    try{
      const res=await post('watch',{},signal);
      const reader=res.body.getReader(),decoder=new TextDecoder();
      let pending='';
      while(!signal.aborted){
        const {done,value}=await reader.read();
        if(done||signal.aborted)break;
        pending+=decoder.decode(value,{stream:true});
        const lines=pending.split('\n');pending=lines.pop();
        for(const line of lines)if(line&&!signal.aborted)receive(JSON.parse(line));
      }
    }catch(e){
      if(signal.aborted)return;
      if(/Room not found|seat is unavailable/.test(e.message))return disconnect(e.message);
      console.warn(e);
    }
    if(!signal.aborted){
      if(match.hidden)toast('Reconnecting to host…');
      else interruption('Reconnecting to host…');
      await new Promise(r=>setTimeout(r,1400));
    }
  }
}
for(const cover of document.querySelectorAll('.cover')){
  const game=cover.dataset.game;
  paint(cover.querySelector('canvas'),game);
  cover.querySelector('.count').innerHTML='<svg width="23" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"><circle cx="9" cy="8" r="3.5"/><path d="M2 20v-1a7 5 0 0 1 14 0v1m0-15a3.5 3.5 0 0 1 0 6m2 3q4 1 4 6"/></svg>2–4 players';
  cover.querySelector('.host').onclick=()=>enter(game);
}
$('#join').onclick=()=>enter(null);
$('.help').onclick=showHelp;
if(cloud)$('#connection').textContent='Online · Worldwide rooms';
else fetch('/api/host').then(r=>r.json()).then(info=>{
  links=info.links;
  inviteIndex=Math.max(0,links.indexOf(location.origin));
  $('#connection').textContent=links.length?'Local network · '+new URL(links[inviteIndex]).host:'This computer only';
  if(room?.phase==='lobby')lobby();
}).catch(()=>$('#connection').textContent='Host unavailable');
const code=urlCode();
if(cloud)findSeats(code);
else if(code){
  const token=sessionStorage.getItem('abner.room.'+code);
  if(token)connect({code,token});
  else findSeats(code);
}else findSeats();
