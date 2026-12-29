import {boot} from './signin.js';
import {api} from './convex/_generated/api';
import {inflateSync,gunzipSync} from 'fflate';

// Share one download across warmup and game launch. Retry on network failure.
let library;
function roster(){
  if(!library)library=fetch(process.env.ROSTER).then(async response=>{
    if(!response.ok)throw Error('Unit library unavailable.');
    if(response.body&&typeof DecompressionStream==='function'){
      return new Response(response.body.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
    }
    return gunzipSync(new Uint8Array(await response.arrayBuffer())).buffer;
  }).catch(error=>{library=undefined;throw error;});
  return library;
}

const unpack=buffer=>JSON.parse(new TextDecoder().decode(inflateSync(new Uint8Array(buffer))));
class OrderTimeout extends Error {}
const explain=e=>e instanceof OrderTimeout?e:new Error(typeof e.data==='string'?e.data:'The game service is unavailable. Please retry.');
function acknowledgement(client,id){
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>{stop();reject(new OrderTimeout('Order timed out. Check the battlefield.'));},15000);
    const stop=client.onUpdate(api.battle.reply,{id},text=>{
      if(text!==null){clearTimeout(timer);stop();resolve(JSON.parse(text));}
    },e=>{clearTimeout(timer);stop();reject(e);});
  });
}

boot(async(client,profile)=>{
  let game;
  async function post(action,d){
    let value;
    try{
      if(action==='create'||action==='join'){
        const code=await client.mutation(api.rooms.enter,action==='join'?{code:d.code}:
          {setup:{game:d.game,map:d.map,slots:d.slots,climate:d.climate,humansOnly:d.humansOnly,rules:d.rules}});
        return {code};
      }
      if(action==='order'){
        const {code,serial,op,args,round}=d;
        if(game==='empires')value=JSON.parse(await client.mutation(api.campaign.order,{code,serial,op,args,round}));
        else if(op==='catalog'||op==='map')value=unpack(await client.query(api.rooms.asset,{code,serial,kind:op}));
        else value=await acknowledgement(client,await client.mutation(api.battle.send,{code,serial,op,args}));
      }else{
        await client.mutation(api.rooms.control,{op:action,code:d.code,ready:d.ready,index:d.seat,serial:d.serial,
          guest:d.guest,hidden:action==='ping'?document.hidden:undefined});
        return {};
      }
    }catch(e){throw explain(e);}
    if(value.error)throw Error(value.error);
    return value;
  }

  function watch(code,signal,receive,interrupt){
    let last='',fault;
    const stop=client.onUpdate(api.rooms.watch,{code},packet=>{
      if(signal.aborted)return;
      if(!packet)return receive({type:'closed',message:'This room is closed or your seat was released.'});
      const {room,data}=packet;
      game=room.settings.game;
      const tag=JSON.stringify(room);
      if(tag!==last){
        last=tag;receive(room);
      }
      if(packet.fault||packet.fault!==fault){fault=packet.fault;interrupt(fault||'');}
      if(data)receive({type:'state',serial:room.serial,view:unpack(data)});
    },()=>interrupt('Session interrupted. Reload to reconnect.'));
    const pulse=()=>post('ping',{code}).catch(e=>{
      if(!signal.aborted&&e.message==='Room expired.')receive({type:'closed',message:e.message});
    });
    document.addEventListener('visibilitychange',pulse,{signal});
    const timer=setInterval(pulse,10000);
    // A mutation also changes the pending request count. Only send a fresh
    // heartbeat on a socket transition, never in response to a heartbeat.
    let connected=client.connectionState().isWebSocketConnected;
    const net=client.subscribeToConnectionState(state=>{
      if(connected===state.isWebSocketConnected||signal.aborted)return;
      connected=state.isWebSocketConnected;
      if(!connected)interrupt('Reconnecting to the match…');
      else {last='';interrupt(fault||'');pulse();}
    });
    signal.addEventListener('abort',()=>{clearInterval(timer);stop();net?.();},{once:true});
    pulse();
  }

  window.abnerOnline={name:profile.name,post,watch,roster,resume:()=>client.query(api.rooms.resume,{})};
  const path='/lobby.js';
  await import(path);
});
