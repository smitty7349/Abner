import type {MutationCtx,QueryCtx} from './_generated/server';
import type {Doc,Id} from './_generated/dataModel';
import {award} from './players';
import {deflateSync} from 'fflate';

export const MAP=-1, CAT=-2, SAVE=-3;
export const bytes=(s:string)=>new Uint8Array(deflateSync(new TextEncoder().encode(s),{level:1})).buffer;
export async function frame(ctx:QueryCtx|MutationCtx,room:Id<'rooms'>,seat:number){
  return ctx.db.query('frames').withIndex('view',q=>q.eq('room',room).eq('seat',seat)).unique();
}
export async function put(ctx:MutationCtx,r:Doc<'rooms'>,seat:number,data:ArrayBuffer){
  const old=await frame(ctx,r._id,seat);
  if(old)await ctx.db.patch(old._id,{frame:data});
  else await ctx.db.insert('frames',{room:r._id,seat,frame:data});
}
export async function publish(ctx:MutationCtx,r:Doc<'rooms'>,views:string[]){
  const first=JSON.parse(views[0]);
  if(first.error||views.length!==r.seats.length)throw Error('Invalid engine state');
  const done=first.winner>=0;
  for(const [i,text] of views.entries()){
    const view=JSON.parse(text);
    r.seats[i].eliminated=!!view.eliminated;
    await put(ctx,r,i,bytes(text));
    if(done)await award(ctx,r,i,view);
  }
  if(done||r.phase==='starting'||r.settings.game==='empires'||r.paused){
    await ctx.db.patch(r._id,{phase:done?'finished':'running',active:first.active??-1,round:first.round??0,
      seats:r.seats,paused:false,expires:Date.now()+(done?1800000:86400000)});
  }
}
