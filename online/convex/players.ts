import {query,mutation,type MutationCtx,type QueryCtx} from './_generated/server';
import {v,ConvexError} from 'convex/values';
import {accounts} from './auth';
import {stats,result,skills} from './schema';
import {mailConfigured} from './email';
import type {Doc} from './_generated/dataModel';

export function fail(message:string):never{throw new ConvexError(message)}
export async function byAccount(ctx:QueryCtx|MutationCtx,subject:string){
  return ctx.db.query('players').withIndex('account',q=>q.eq('subject',subject)).unique();
}
export async function player(ctx:QueryCtx|MutationCtx){
  const user=await accounts.safeGetAuthUser(ctx);
  if(!user)fail('Sign in to play.');
  return (await byAccount(ctx,user._id))??fail('Choose a name first.');
}

/** Anyone can check delivery availability, without reading the sender or key. */
export const emailReady=query({args:{},returns:v.boolean(),handler:async()=>mailConfigured()});

function career(p:Doc<'players'>|null){
  const xp=p?.xp??0,level=1+Math.floor(xp/100);
  const skills=p?.skills??{logistics:0,industry:0,commerce:0};
  const spent=skills.logistics+skills.industry+skills.commerce;
  return {xp,level,skills,unspent:Math.min(30,level-1)-spent};
}

/** One point per level, up to ten ranks in each of the three skills. */
export const trainSkill=mutation({args:{key:v.union(v.literal('logistics'),v.literal('industry'),v.literal('commerce'))},
 returns:v.null(),handler:async(ctx,{key})=>{
  const p=await player(ctx),{skills,unspent}=career(p);
  if(skills[key]>=10)fail('That skill is fully trained.');
  if(unspent<1)fail('Earn another skill point in a multiplayer game.');
  await ctx.db.patch(p._id,{skills:{...skills,[key]:skills[key]+1}});
  return null;
}});

/** Only the signed-in player sees their history. */
export const profile=query({args:{},returns:v.union(v.null(),v.object({
  id:v.string(),name:v.string(),career:v.object({xp:v.number(),level:v.number(),unspent:v.number(),skills}),stats:v.array(stats),recent:v.array(v.object(result))
})),handler:async ctx=>{
  const user=await accounts.safeGetAuthUser(ctx);
  if(!user)return null;
  const p=await byAccount(ctx,user._id);
  const rows=p?await ctx.db.query('results').withIndex('history',q=>q.eq('player',p._id)).order('desc').take(12):[];
  return {id:user._id,career:career(p),name:p?.name??'',stats:p?.stats??[],recent:rows.map(({_id,_creationTime,player,...row})=>row)};
}});

/** A verified account can claim one public commander name. */
export const name=mutation({args:{name:v.string()},returns:v.null(),handler:async(ctx,args)=>{
  const user=await accounts.safeGetAuthUser(ctx);
  if(!user||!user.emailVerified)fail('Verify your email first.');
  const name=args.name.trim();
  if(!/^[\p{L}\p{N} ._'-]{1,20}$/u.test(name))fail('Choose a name of 1–20 letters or numbers.');
  const current=await byAccount(ctx,user._id);
  if(!current)await ctx.db.insert('players',{subject:user._id,name,stats:[]});
  return null;
}});

// Called in the same transaction as the running → finished transition.
export async function award(ctx:MutationCtx,r:Doc<'rooms'>,seat:number,view:{winner:number;time?:number;scores?:number[];culture?:number;round?:number}){
  if(r.practice)return;
  const p=await ctx.db.get(r.seats[seat].id);
  if(!p)return;
  const {game,map,slots}=r.settings;
  const score=game==='abner'?(view.scores?.[seat]??0):(view.culture??0);
  const outcome=view.winner>=slots?'draw':view.winner===seat?'win':'loss';
  await ctx.db.insert('results',{player:p._id,game,map,players:slots,humans:r.seats.length,outcome,
    score,length:Math.round(view.time??view.round??0),finishedAt:Date.now()});
  const totals=p.stats.find(s=>s.game===game)??{game,wins:0,draws:0,losses:0,played:0,bestScore:0};
  totals.played++;
  totals[outcome==='win'?'wins':outcome==='draw'?'draws':'losses']++;
  totals.bestScore=Math.max(score,totals.bestScore);
  const bonus=r.seats.length>1?(outcome==='win'?100:outcome==='draw'?75:50):0;
  await ctx.db.patch(p._id,{xp:(p.xp??0)+bonus,stats:[...p.stats.filter(s=>s.game!==game),totals]});
}
