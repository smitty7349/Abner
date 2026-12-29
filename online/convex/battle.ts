import {v} from 'convex/values';
import {internal} from './_generated/api';
import {internalAction,internalMutation,internalQuery,mutation,query,type MutationCtx} from './_generated/server';
import type {Id} from './_generated/dataModel';
import {player,fail} from './players';
import {expired,membership,present} from './rooms';
import {MAP,CAT,frame,put,publish,bytes} from './frames';
import {inflateSync} from 'fflate';
import {engine,init} from './engine';
import battleModule from './abner.wasm';

const JOURNAL=-4,TAIL=-5;
const runnerArg={runner:v.optional(v.number())};
const match={id:v.id('rooms'),serial:v.number()};
const actions=new Set(['train','loaded','build','move','patrol','hold','follow','stop','upgrade','cancel','stance']);
const ack=v.object({id:v.id('orders'),text:v.string()});
const job=v.object({id:v.id('orders'),line:v.string()});
type Job={id:Id<'orders'>;line:string};
type Ack={id:Id<'orders'>;text:string};
type Event=[number,string];

/** A commander can submit bounded orders for their seat in the current battle only. */
export const send=mutation({args:{code:v.string(),serial:v.number(),op:v.string(),args:v.array(v.number())},
 returns:v.id('orders'),handler:async(ctx,{code,serial,op,args})=>{
  const {r,p,seat}=await membership(ctx,code);
  if(r.settings.game!=='abner'||r.phase!=='running'||r.serial!==serial)fail('Match unavailable.');
  if(r.paused)fail('Waiting for another player.');
  if(!actions.has(op)||args.length>131||args.some(n=>!Number.isSafeInteger(n)||Math.abs(n)>10000000))fail('Invalid order.');
  const now=Date.now(),fresh=!p.window||now-p.window>1000;
  const requests=fresh?1:(p.requests??0)+1;
  if(requests>10)fail('Too many orders. Give it a moment.');
  const queued=await ctx.db.query('orders').withIndex('bySender',q=>q.eq('room',r._id).eq('pending',true).eq('owner',p._id)).take(32);
  if(queued.length>=32)fail('Please wait for your previous orders.');
  await ctx.db.patch(p._id,{window:fresh?now:p.window,requests});
  const recent=await ctx.db.query('orders').withIndex('owner',q=>q.eq('owner',p._id).eq('pending',false)).take(20);
  for(const row of recent)if(now-row._creationTime>10000)await ctx.db.delete(row._id);
  return ctx.db.insert('orders',{room:r._id,seat,owner:p._id,pending:true,line:[seat,op,...args].join(' ')});
}});

/** Only the sender may read an order acknowledgement. */
export const reply=query({args:{id:v.id('orders')},returns:v.union(v.string(),v.null()),handler:async(ctx,{id})=>{
  const p=await player(ctx),item=await ctx.db.get(id);
  if(!item||item.owner!==p._id)fail('Order unavailable.');
  return item.reply??null;
}});

/** The game runner loads a server-owned map seed and compact replay for its time slice. */
export const load=internalQuery({args:{...match,...runnerArg},returns:v.union(v.null(),v.object({line:v.string(),seats:v.number(),history:v.optional(v.bytes())})),
 handler:async(ctx,{id,serial,runner=0})=>{
  const r=await ctx.db.get(id);
  if(!r||expired(r)||r.serial!==serial||!['running','starting'].includes(r.phase)||r.settings.game!=='abner')return null;
  if(runner>0?runner!==(r.runner??0)+1:(r.runner??0)!==0)return null;
  return {line:init(r),seats:r.seats.length,history:(await frame(ctx,id,JOURNAL))?.frame};
}});

// The old runner publishes until this transaction. Its next commit must
// fail the runner check, so any requests still pending go to the successor.
export const takeOver=internalMutation({args:{...match,runner:v.number()},returns:v.union(v.null(),v.bytes()),
 handler:async(ctx,{id,serial,runner})=>{
  const r=await ctx.db.get(id);
  if(!r||expired(r)||r.serial!==serial||r.phase!=='running'||r.settings.game!=='abner'||
      runner!==(r.runner??0)+1)return null;
  const tail=await frame(ctx,id,TAIL);
  if(!tail)throw Error('Battle handoff unavailable');
  await ctx.db.patch(id,{runner});
  return tail.frame;
}});

async function pending(ctx:MutationCtx,id:Id<'rooms'>){
  const rows=await ctx.db.query('orders').withIndex('pending',q=>q.eq('room',id).eq('pending',true)).take(40);
  return rows.map(o=>({id:o._id,line:o.line}));
}

async function drain(ctx:MutationCtx,id:Id<'rooms'>){
  const rest=await ctx.db.query('orders').withIndex('pending',q=>q.eq('room',id).eq('pending',true)).take(128);
  for(const order of rest)await ctx.db.patch(order._id,{pending:false,reply:JSON.stringify({error:'This battle ended before the order was executed.'})});
}

/** One internal transaction publishes each player's view, receipts and final stats. */
export const commit=internalMutation({args:{...match,...runnerArg,tail:v.optional(v.bytes()),views:v.array(v.string()),acks:v.array(ack),
  map:v.optional(v.bytes()),catalog:v.optional(v.bytes()),history:v.optional(v.bytes()),abort:v.optional(v.boolean())},
 returns:v.object({stop:v.boolean(),paused:v.boolean(),jobs:v.array(job)}),
 handler:async(ctx,{id,serial,runner=0,views,acks,map,catalog,history,tail,abort})=>{
  const r=await ctx.db.get(id),stop={stop:true,paused:false,jobs:[]};
  if(!r||expired(r)||r.serial!==serial||(r.runner??0)!==runner||!['running','starting'].includes(r.phase)||r.settings.game!=='abner')return stop;
  if(abort){
    await drain(ctx,id);
    await ctx.db.patch(id,{phase:'finished',paused:false,expires:Date.now()+1800000,fault:'Battle interrupted. No result was recorded. The room owner can start a rematch.'});
    return stop;
  }
  if(map&&catalog){await put(ctx,r,MAP,map);await put(ctx,r,CAT,catalog);}
  for(const a of acks)await ctx.db.patch(a.id,{pending:false,reply:a.text});
  if(views.length){
    await publish(ctx,r,views);
    if(JSON.parse(views[0]).winner>=0){await drain(ctx,id);return stop;}
  }
  const paused=r.seats.some(p=>!present(p));
  if(Date.now()-(r.wake??0)>30000||r.phase==='starting'||r.paused){
    await ctx.db.patch(id,{wake:Date.now(),expires:Date.now()+120000});
  }
  if(paused!==r.paused||(paused&&views.length))await ctx.db.patch(id,{paused});
  if(tail)await put(ctx,r,TAIL,tail);
  if(history){
    await put(ctx,r,JOURNAL,history);
    // Pre-upgrade actions send only a journal and expect to stop immediately.
    if(!tail){
      await ctx.scheduler.runAfter(0,internal.battle.run,{id,serial});
      return stop;
    }
    await ctx.scheduler.runAfter(0,internal.battle.run,{id,serial,runner:runner+1});
  }
  return {stop:false,paused,jobs:paused?[]:await pending(ctx,id)};
}});

// Start the next action early. It reconstructs the journal while the current
// action continues to handle live orders and publish frames. Only orders and
// ticks since the journal snapshot need to be replayed after the swap.
/** Run a real-time match. Only the scheduler invokes this action. */
export const run=internalAction({args:{...match,...runnerArg},returns:v.null(),handler:async(ctx,{id,serial,runner=0}):Promise<null>=>{
  const ref={id,serial,runner};
  try{
    const state=await ctx.runQuery(internal.battle.load,ref);
    if(!state)return null;
    const sim=engine(battleModule);
    if(JSON.parse(sim.run(state.line)).error)throw Error('Invalid battlefield');
    const events:Event[]=[];
    let tick=0;
    function advance(target:number){
      while(tick<target){
        const n=Math.min(20,target-tick);
        sim.run('-1 step '+n);tick+=n;
      }
    }
    function replay(data:ArrayBuffer){
      const saved:{events:Event[];tick:number}=JSON.parse(new TextDecoder().decode(inflateSync(new Uint8Array(data))));
      for(const [when,line] of saved.events){
        advance(when);
        if(!JSON.parse(sim.run(line)).ok)throw Error('Battle replay diverged');
        events.push([when,line]);
      }
      advance(saved.tick);
    }
    if(state.history)replay(state.history);
    if(runner>0){
      if(!state.history)throw Error('Missing battle journal');
      const tail=await ctx.runMutation(internal.battle.takeOver,ref);
      if(!tail)return null;
      replay(tail);
    }
    const snapshot=()=>Array.from({length:state.seats},(_,i)=>sim.run(i+' state'));
    const start=Date.now();
    let latest=start,pausedAt=0,split=-1,handoffAt=0;
    let data:{stop:boolean;paused:boolean;jobs:Job[]}=await ctx.runMutation(internal.battle.commit,{
      ...ref,views:snapshot(),acks:[],...(!state.history?{map:bytes(sim.run('0 map')),catalog:bytes(sim.run('0 catalog'))}:{})
    });
    while(!data.stop){
      const wait=Math.max(1,(data.paused?1000:200)-(Date.now()-latest));
      await new Promise(resolve=>setTimeout(resolve,wait));
      const now=Date.now(),acks:Ack[]=[];
      if(data.paused){
        if(!pausedAt)pausedAt=now;
        if(now-pausedAt>180000)throw Error('Reconnect time expired');
        latest=now;
      }else{
        pausedAt=0;
        for(const j of data.jobs){
          const text=sim.run(j.line);
          if(JSON.parse(text).ok)events.push([tick,j.line]);
          acks.push({id:j.id,text});
        }
        const steps=Math.min(20,Math.max(1,Math.floor((now-latest)/50)));
        advance(tick+steps);
        latest=Math.max(now-49,latest+steps*50);
      }
      // Leave ample time for a slow successor to catch up before the
      // action deadline. Each publisher can schedule only one successor.
      const handoff=split<0&&now-start>=195000&&!data.paused;
      if(handoff){split=events.length;handoffAt=now;}
      if(split>=0&&now-handoffAt>120000)throw Error('Battle handoff timed out');
      data=await ctx.runMutation(internal.battle.commit,{...ref,acks,views:data.paused?[]:snapshot(),
        ...(handoff?{history:bytes(JSON.stringify({events,tick}))}:{}),
        ...(split>=0?{tail:bytes(JSON.stringify({events:events.slice(split),tick}))}:{})});
    }
  }catch(error){
    await ctx.runMutation(internal.battle.commit,{...ref,views:[],acks:[],abort:true});
    throw error;
  }
  return null;
}});
