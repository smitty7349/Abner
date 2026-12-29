import {v} from 'convex/values';
import {internal} from './_generated/api';
import {internalMutation,mutation,query,type MutationCtx,type QueryCtx} from './_generated/server';
import type {Doc} from './_generated/dataModel';
import {player,fail} from './players';
import {settings,phase} from './schema';
import {frame,MAP,CAT} from './frames';

const alphabet='ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
export const present=(p:{seen:number;eliminated:boolean;hidden?:boolean},lobby=false)=>
  p.eliminated||Date.now()-p.seen<(lobby||p.hidden?90000:25000);
export const expired=(r:Doc<'rooms'>)=>r.expires<=Date.now();
function valid(n:number,max:number,min=0){return Number.isSafeInteger(n)&&n>=min&&n<=max}
function validateSetup(s:Doc<'rooms'>['settings']){
  if(!valid(s.slots,4,2)||!valid(s.map,s.game==='abner'?11:4)||!valid(s.climate,2))fail('Invalid setup.');
  const x=s.rules;
  if(!x)return;
  if(!valid(x.difficulty,2))fail('Invalid difficulty.');
  if('minutes' in x){
    if(s.game!=='abner'||![10,15,20,30].includes(x.minutes)||![500,700,1000,2000].includes(x.metal)||
       ![0,2000,4000,8000].includes(x.points)||![5,10,20].includes(x.outposts)||![75,100,125,150].includes(x.pace))
      fail('Invalid battle settings.');
    if(x.points>x.minutes*120*x.outposts)fail('Choose a lower target, more outposts or more time.');
  }else if(s.game!=='empires'||![115,250,500,1000].includes(x.credits)||
           ![16,50,100,200].includes(x.ore)||![60,120,180,240].includes(x.rounds)){
    fail('Invalid campaign settings.');
  }
}
export async function membership(ctx:QueryCtx|MutationCtx,code:string){
  const p=await player(ctx),r=p.room?await ctx.db.get(p.room):null;
  const seat=r?.seats.findIndex(s=>s.id===p._id)??-1;
  if(!r||r.code!==code||seat<0)fail('That seat is unavailable. Join again.');
  if(expired(r))fail('Room expired.');
  return {p,r,seat};
}
async function clear(ctx:MutationCtx,r:Doc<'rooms'>){
  for(const row of await ctx.db.query('frames').withIndex('view',q=>q.eq('room',r._id)).take(12))await ctx.db.delete(row._id);
  // At most 32 pending orders and 121 retained replies per player.
  for(const row of await ctx.db.query('orders').withIndex('pending',q=>q.eq('room',r._id)).take(640))await ctx.db.delete(row._id);
}
async function drop(ctx:MutationCtx,r:Doc<'rooms'>){
  await clear(ctx,r);
  for(const {id} of r.seats){
    const p=await ctx.db.get(id);
    if(p?.room===r._id)await ctx.db.patch(id,{room:undefined});
  }
  await ctx.db.delete(r._id);
}
/** Expire abandoned games in bounded groups. Only scheduled by Convex. */
export const clean=internalMutation({args:{},returns:v.null(),handler:async ctx=>{
  const expired=await ctx.db.query('rooms').withIndex('expiry',q=>q.lt('expires',Date.now())).take(3);
  for(const r of expired)await drop(ctx,r);
  if(expired.length===3)await ctx.scheduler.runAfter(0,internal.rooms.clean,{});
  return null;
}});

/** Authenticated players can resume their own room on any device. */
export const resume=query({args:{},returns:v.union(v.null(),v.object({code:v.string(),game:v.string()})),handler:async ctx=>{
  const p=await player(ctx),r=p.room?await ctx.db.get(p.room):null;
  return r&&!expired(r)?{code:r.code,game:r.settings.game}:null;
}});
/** Players may create or join a single lobby. The caller never supplies their seat. */
export const enter=mutation({args:{code:v.optional(v.string()),setup:v.optional(settings)},returns:v.string(),handler:async(ctx,{setup,code})=>{
  const p=await player(ctx);
  if(p.room){
    const current=await ctx.db.get(p.room);
    if(current&&!expired(current)){
      if(current.code===code)return current.code;
      fail('Resume your current room and leave it first.');
    }
  }
  const seat={id:p._id,skills:p.skills,name:p.name,ready:false,seen:Date.now(),eliminated:false};
  if(setup){
    validateSetup(setup);
    let tag='';
    do{tag=Array.from({length:7},()=>alphabet[Math.floor(Math.random()*alphabet.length)]).join('');}
    while(await ctx.db.query('rooms').withIndex('code',q=>q.eq('code',tag)).unique());
    const id=await ctx.db.insert('rooms',{settings:setup,seats:[seat],code:tag,phase:'lobby',serial:0,
      seed:0,expires:Date.now()+1800000,round:0,active:0,paused:false,busy:false});
    await ctx.db.patch(p._id,{room:id});
    return tag;
  }
  if(!code||!/^([A-Z2-9]){7}$/.test(code))fail('Check the room code.');
  const r=await ctx.db.query('rooms').withIndex('code',q=>q.eq('code',code)).unique();
  if(!r)fail('Room not found. Check your invite.');
  if(expired(r))fail('Room expired.');
  if((r.phase!=='lobby'&&!r.practice)||r.seats.length>=r.settings.slots)fail('Room full or already playing.');
  if(r.seats.some(s=>s.name.toLowerCase()===p.name.toLowerCase()))seat.name=p.name.slice(0,17)+' '+(r.seats.length+1);
  // Supersede any running AI session in the same transaction that grants
  // the guest a seat. Old engine jobs and orders cannot affect the lobby.
  if(r.practice)await resetRoom(ctx,r,[r.seats[0],seat]);
  else await ctx.db.patch(r._id,{seats:[...r.seats,seat],expires:Date.now()+1800000});
  await ctx.db.patch(p._id,{room:r._id});
  return r.code;
}});

async function resetRoom(ctx:MutationCtx,r:Doc<'rooms'>,seats:Doc<'rooms'>['seats']){
  await clear(ctx,r);
  await ctx.db.patch(r._id,{phase:'lobby',practice:false,runner:0,serial:r.serial+1,seed:0,round:0,active:0,
    expires:Date.now()+1800000,fault:undefined,paused:false,busy:false,wake:undefined,
    seats:seats.filter(s=>s.seen!==-1).map(s=>({...s,ready:false,eliminated:false}))});
}

/** Owners control starts, seat removal and rematches. Guests handle their own readiness. */
export const control=mutation({args:{code:v.string(),op:v.string(),ready:v.optional(v.boolean()),index:v.optional(v.number()),
 serial:v.optional(v.number()),guest:v.optional(v.id('players')),hidden:v.optional(v.boolean())},
 returns:v.null(),handler:async(ctx,{code,op,index,ready,guest,hidden,serial:expected})=>{
  const {r,p,seat}=await membership(ctx,code);
  const host=seat===0;
  // Bind destructive controls to the board the user actually confirmed.
  // Older clients remain compatible in rooms created before custom rules.
  if(op!=='ping'&&(expected!==undefined||r.settings.rules)&&expected!==r.serial)
    fail('This match has changed. Check the current room.');
  if(host&&op==='close'){await drop(ctx,r);return null;}
  if(op==='ping'){
    r.seats[seat].seen=Date.now();
    r.seats[seat].hidden=!!hidden;
    // A connected but idle tab must not keep an abandoned game alive.
    await ctx.db.patch(r._id,{seats:r.seats,...(r.phase==='lobby'?{expires:Date.now()+1800000}:{})});
    return null;
  }
  // A campaign can wait a day for the next turn. A guest may explicitly
  // abandon a stalled campaign once the active player has been away 3 min.
  if(!host&&op==='abandon'&&r.phase==='running'&&r.settings.game==='empires'){
    const next=r.seats[r.active];
    if(r.seats[seat].eliminated)fail('You can leave your seat without ending this campaign.');
    if(expected!==r.serial||r.active===seat||!next||Date.now()-next.seen<180000)
      fail('The current player must be away for three minutes.');
    r.seats[seat].seen=-1;
    await ctx.db.patch(r._id,{seats:r.seats,phase:'finished',paused:false,expires:Date.now()+1800000,
      fault:'A guest left the stalled campaign. No result was recorded. The host can start a rematch.'});
    await ctx.db.patch(p._id,{room:undefined});
    return null;
  }
  if(!host&&op==='leave'&&(r.phase==='finished'||(r.phase==='running'&&r.seats[seat].eliminated))){
    // Maintain seat numbers for the final views until the owner resets.
    r.seats[seat].seen=-1;
    await ctx.db.patch(r._id,{seats:r.seats});
    await ctx.db.patch(p._id,{room:undefined});
    return null;
  }
  if(host&&op==='reset'&&(r.phase==='finished'||r.practice)){
    await resetRoom(ctx,r,r.seats);
    return null;
  }
  if(r.phase!=='lobby')fail('The match is not in the lobby.');
  if(op==='ready'){
    r.seats[seat].ready=!!ready;r.seats[seat].seen=Date.now();
    await ctx.db.patch(r._id,{seats:r.seats});
  }else if((op==='leave'&&!host)||(host&&op==='remove'&&index!==undefined&&valid(index,r.seats.length-1,1))){
    if(host&&r.seats[index!].id!==guest)fail('The guest list changed. Select the player again.');
    const [leaver]=r.seats.splice(host?index!:seat,1);
    await ctx.db.patch(leaver.id,{room:undefined});
    await ctx.db.patch(r._id,{seats:r.seats});
  }else if(host&&(op==='start'||op==='practice')){
    const practice=op==='practice';
    if(practice&&r.seats.length!==1)fail('Practice is only available while waiting alone.');
    if(!practice&&r.settings.humansOnly&&r.seats.length!==r.settings.slots)fail('Invite a player for each open seat.');
    r.seats[0].seen=Date.now();
    if(r.seats.some((s,i)=>!present(s,true)||(i&&!s.ready)))fail('Wait for everyone to be ready.');
    const previous=practice?p.lastPractice:p.lastStart;
    if(previous&&Date.now()-previous<30000)fail('Please wait 30 seconds between starts.');
    // Only real-time battles hold a continuously running action. Stored
    // campaigns retain their 24-hour resume window without reserving one.
    if(r.settings.game==='abner'){
      const count=async (phase:'running'|'starting')=>(await ctx.db.query('rooms')
        .withIndex('activeGame',q=>q.eq('settings.game','abner').eq('phase',phase).gt('expires',Date.now())).take(8)).length;
      if(await count('running')+await count('starting')>=8)fail('All live battle slots are busy. Try again later.');
    }
    const serial=r.serial+1;
    await ctx.db.patch(p._id,practice?{lastPractice:Date.now()}:{lastStart:Date.now()});
    await ctx.db.patch(r._id,{phase:'starting',practice,runner:0,seats:r.seats,serial,seed:1+Math.floor(Math.random()*999999),wake:Date.now(),expires:Date.now()+120000});
    const start=r.settings.game==='abner'?internal.battle.run:internal.campaign.start;
    await ctx.scheduler.runAfter(0,start,{id:r._id,serial});
  }else fail('Only the owner can do that.');
  return null;
}});

const publicPlayer=v.object({name:v.string(),online:v.boolean(),ready:v.boolean(),ai:v.boolean(),eliminated:v.boolean(),guest:v.optional(v.id('players'))});
/** Members receive public roster details plus only their own filtered frame. */
export const watch=query({args:{code:v.string()},returns:v.union(v.null(),v.object({
  room:v.object({type:v.literal('room'),settings,practice:v.boolean(),serial:v.number(),seat:v.number(),phase,paused:v.boolean(),players:v.array(publicPlayer)}),
  data:v.optional(v.bytes()),fault:v.optional(v.string())})),handler:async(ctx,{code})=>{
  const p=await player(ctx);
  const r=p.room?await ctx.db.get(p.room):null;
  if(!r||r.code!==code||expired(r))return null;
  const seat=r.seats.findIndex(s=>s.id===p._id);
  if(seat<0)return null;
  const players=r.seats.map((s,i)=>({name:s.name,ready:s.ready,online:s.seen!==-1&&present(s,r.phase==='lobby'),eliminated:s.eliminated,ai:false,
    ...(seat===0&&i>0&&r.phase==='lobby'?{guest:s.id}:{})}));
  if(r.phase!=='lobby')while(players.length<r.settings.slots)players.push({name:'CPU '+(players.length+1),ready:true,online:true,eliminated:false,ai:true});
  const data=(await frame(ctx,r._id,seat))?.frame;
  return {room:{type:'room' as const,seat,settings:r.settings,practice:!!r.practice,serial:r.serial,phase:r.phase,
    paused:r.paused,players},data,fault:r.fault};
}});

/** Return only the public terrain or unit catalogue for this match. */
export const asset=query({args:{code:v.string(),serial:v.number(),kind:v.union(v.literal('map'),v.literal('catalog'))},returns:v.bytes(),
 handler:async(ctx,{code,serial,kind})=>{
  const {r}=await membership(ctx,code);
  if(r.serial!==serial||r.settings.game!=='abner')fail('Wrong match.');
  return (await frame(ctx,r._id,kind==='map'?MAP:CAT))?.frame??fail('Map unavailable.');
}});
