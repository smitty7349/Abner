import {defineSchema,defineTable} from 'convex/server';
import {v} from 'convex/values';

export const game=v.union(v.literal('abner'),v.literal('empires'));
export const stats=v.object({game,played:v.number(),wins:v.number(),draws:v.number(),losses:v.number(),bestScore:v.number()});
export const result={game,map:v.number(),players:v.number(),humans:v.number(),
  outcome:v.union(v.literal('win'),v.literal('loss'),v.literal('draw')),
  score:v.number(),length:v.number(),finishedAt:v.number()};
const seat=v.object({id:v.id('players'),name:v.string(),ready:v.boolean(),seen:v.number(),eliminated:v.boolean()});
export const phase=v.union(v.literal('lobby'),v.literal('starting'),v.literal('running'),v.literal('finished'));
export const settings=v.object({game,map:v.number(),climate:v.number(),slots:v.number(),humansOnly:v.optional(v.boolean())});

export default defineSchema({
  players:defineTable({subject:v.string(),name:v.string(),room:v.optional(v.id('rooms')),stats:v.array(stats),
    lastStart:v.optional(v.number()),window:v.optional(v.number()),requests:v.optional(v.number())}).index('account',['subject']),
  results:defineTable({player:v.id('players'),...result}).index('history',['player','finishedAt']),
  rooms:defineTable({code:v.string(),settings,phase,serial:v.number(),seats:v.array(seat),
    expires:v.number(),seed:v.number(),round:v.number(),active:v.number(),paused:v.boolean(),busy:v.boolean(),
    fault:v.optional(v.string()),wake:v.optional(v.number())}).index('code',['code']).index('expiry',['expires']).index('phase',['phase']),
  frames:defineTable({room:v.id('rooms'),seat:v.number(),frame:v.bytes()}).index('view',['room','seat']),
  orders:defineTable({room:v.id('rooms'),seat:v.number(),line:v.string(),owner:v.id('players'),pending:v.boolean(),reply:v.optional(v.string())})
    .index('pending',['room','pending']).index('owner',['owner','pending']),
});
