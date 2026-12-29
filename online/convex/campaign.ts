import {v} from 'convex/values';
import {internalMutation,mutation,type MutationCtx} from './_generated/server';
import type {Doc} from './_generated/dataModel';
import module from './empires.wasm';
import {engine,init} from './engine';
import {frame,put,publish,SAVE} from './frames';
import {expired,membership} from './rooms';
import {fail} from './players';

const read=new Set(['inspect','study','build','train','cities','units','diplomacy','policy','victory']);
const changes=new Set(['end','tech','cancelTech','mobilize','allWorkers','act','enqueue','cancel','governor','workers','move','hold','fortify','explore','promote','improve','sail','fleet','fly']);
async function commit(ctx:MutationCtx,r:Doc<'rooms'>,world:ReturnType<typeof engine>){
  await put(ctx,r,SAVE,world.save());
  await publish(ctx,r,r.seats.map((_,i)=>world.run(i+' state')));
}
/** Only the scheduler can seed a new shared campaign. */
export const start=internalMutation({args:{id:v.id('rooms'),serial:v.number()},returns:v.null(),handler:async(ctx,{id,serial})=>{
  const r=await ctx.db.get(id);
  if(!r||expired(r)||r.serial!==serial||r.phase!=='starting'||r.settings.game!=='empires')return null;
  const world=engine(module);
  if(JSON.parse(world.run(init(r))).error)throw Error('Invalid world setup');
  await commit(ctx,r,world);
  return null;
}});

/** Members can only issue orders when their seat is active in this exact round. */
export const order=mutation({args:{code:v.string(),op:v.string(),serial:v.number(),round:v.number(),args:v.array(v.number())},
 returns:v.string(),handler:async(ctx,{code,op,serial,round,args})=>{
  const {r,seat}=await membership(ctx,code);
  if(r.settings.game!=='empires'||r.serial!==serial||r.phase!=='running')fail('This match has ended.');
  if(r.active!==seat||round!==r.round)fail('Wait for your turn.');
  if((!changes.has(op)&&!read.has(op))||args.length>5||args.some(n=>!Number.isSafeInteger(n)||n< -1||n>100000))fail('Invalid order.');
  const saved=await frame(ctx,r._id,SAVE);
  if(!saved)fail('Campaign unavailable.');
  const world=engine(module);
  world.restore(saved.frame);
  const response=world.run([seat,op,...args].join(' ')),result=JSON.parse(response);
  if(!read.has(op)&&!result.error&&!result.confirm)await commit(ctx,r,world);
  return response;
}});
