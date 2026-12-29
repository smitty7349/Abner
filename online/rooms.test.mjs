// node --test online/rooms.test.mjs. No deployment, credentials or WASM build.
import assert from 'node:assert/strict';
import test from 'node:test';
import {fileURLToPath} from 'node:url';
import {build} from 'esbuild';

// Use the registered Convex handlers, including their membership checks and
// result publication. No scheduled game or authentication service runs here.
const bundle = await build({
  stdin: {
    contents: ['rooms','players','frames','battle','campaign','engine'].map(name =>
      `export * as ${name} from './${name}.ts';`).join('\n'),
    resolveDir: fileURLToPath(new URL('./convex/',import.meta.url))
  },
  format:'esm',platform:'node',bundle:true,write:false,
  plugins:[{name:'offline',setup(builder) {
    builder.onLoad({filter:/[\\/]auth\.ts$/},()=>({
      contents:'export const accounts={safeGetAuthUser:async ctx=>ctx.user}'
    }));
    builder.onResolve({filter:/\.wasm$/},args=>({path:args.path,namespace:'simulation'}));
    builder.onLoad({filter:/.*/,namespace:'simulation'},()=>({contents:'export default null'}));
  }}]
});
const source = bundle.outputFiles[0].text+'\n//# sourceURL=room-handlers.mjs';
const {rooms,players,frames,battle,campaign,engine} = await import('data:text/javascript;base64,'+Buffer.from(source).toString('base64'));

// Return detached documents so modifying a query result cannot silently
// persist a change without the corresponding patch.
function database() {
  const docs = new Map();
  let seq = 0;
  return {
    async insert(table,doc) {
      const id = table+':'+(++seq);
      docs.set(id,{...structuredClone(doc),_id:id,_creationTime:Date.now()});
      return id;
    },
    async get(id) {return structuredClone(docs.get(id)??null)},
    async patch(id,changes) {
      const doc = docs.get(id);
      assert.ok(doc,'Missing document '+id);
      for (const [k,v] of Object.entries(changes)) {
        if (v===undefined) delete doc[k];
        else doc[k]=structuredClone(v);
      }
    },
    async delete(id) {docs.delete(id)},
    query(table) {
      let rows = [...docs.values()].filter(doc=>doc._id.startsWith(table+':'));
      function where(field,match) {
        rows=rows.filter(row=>match(field.split('.').reduce((v,k)=>v[k],row)));
        return bounds;
      }
      const bounds={
        eq:(k,v)=>where(k,n=>n===v),
        gt:(k,v)=>where(k,n=>n>v),
        lt:(k,v)=>where(k,n=>n<v)
      };
      return {
        withIndex(_name,range) {range(bounds);return this},
        filter(predicate) {
          rows=rows.filter(row=>predicate({field:k=>row[k],eq:(a,b)=>a===b}));
          return this;
        },
        order(direction) {if(direction==='desc')rows.reverse();return this},
        async take(n) {return structuredClone(rows.slice(0,n))},
        async unique() {assert.ok(rows.length<=1);return structuredClone(rows[0]??null)}
      };
    }
  };
}

async function lobby(t,game='abner',humansOnly=true) {
  let now=Date.now();
  t.mock.method(Date,'now',()=>now);
  const db=database(), scheduled=[];
  const scheduler={async runAfter(_delay,_fn,args){scheduled.push(args)}};
  async function account(name) {
    const ctx={db,scheduler,user:{_id:name,emailVerified:true}};
    await players.name._handler(ctx,{name});
    return ctx;
  }
  const host=await account('Avery'),guest=await account('Blair');
  const rules=game==='abner'
    ?{difficulty:1,career:false,minutes:10,metal:700,points:0,outposts:5,pace:100}
    :{difficulty:1,career:false,credits:115,ore:16,rounds:120};
  const setup={game,map:0,climate:0,slots:2,humansOnly,rules};
  const code=await rooms.enter._handler(host,{setup});
  const id=(await players.player(host)).room;
  const room=()=>db.get(id);
  const join=ctx=>rooms.enter._handler(ctx,{code});
  const control=async(ctx,op,options={})=>rooms.control._handler(ctx,{code,op,serial:(await room())?.serial,...options});
  const watch=ctx=>rooms.watch._handler(ctx,{code});
  const advance=ms=>{now+=ms};
  async function publish(winner=-1) {
    const r=await room();
    const views=r.seats.map((_,i)=>JSON.stringify(game==='abner'
      ?{winner,time:600,scores:[200,100]}
      :{winner,round:4,active:0,culture:30-i}));
    if (game==='abner') await battle.commit._handler(host,{id,serial:r.serial,views,acks:[]});
    else await frames.publish(host,r,views);
  }
  return {db,host,guest,account,setup,code,id,room,join,control,watch,advance,publish,scheduled};
}

test('a guest can end a stalled campaign only after the active player is away for three minutes',async t=>{
  const {host,guest,setup,join,control,watch,advance,publish,room}=await lobby(t,'empires');
  await join(guest);
  await control(guest,'ready',{ready:true});
  await control(host,'start');
  await publish();
  const {serial}=await room();
  advance(179999);
  await assert.rejects(control(guest,'abandon',{serial}),/three minutes/);
  advance(1);
  await assert.rejects(control(guest,'abandon',{serial:serial-1}),/changed/);
  const {seats}=await room();
  seats[1].eliminated=true;
  await host.db.patch((await room())._id,{seats});
  await assert.rejects(control(guest,'abandon',{serial}),/leave your seat/);
  seats[1].eliminated=false;
  await host.db.patch((await room())._id,{seats});
  await control(guest,'abandon',{serial});
  assert.equal((await watch(host)).room.phase,'finished');
  assert.equal(await watch(guest),null);
  assert.equal((await profile(guest)).career.xp,0);
  await rooms.enter._handler(guest,{setup});
  await control(host,'reset',{serial});
  assert.equal((await watch(host)).room.players.length,1);
});

test('resetting practice manually respects the active match and renews the invitation',async t=>{
  const {host,control,room,join,guest,advance}=await lobby(t);
  await control(host,'practice');
  const {serial,expires}=await room();
  advance(3000);
  await assert.rejects(control(host,'reset',{serial:serial-1}),/changed/);
  await control(host,'reset',{serial});
  assert.ok((await room()).expires>expires);
  await join(guest);
  assert.equal((await room()).phase,'lobby');
});

test('server validates game-specific presets and unreachable targets',async t=>{
  const {guest,setup}=await lobby(t);
  for(const patch of [{difficulty:3},{pace:0},{minutes:10,points:8000,outposts:5},{metal:999999}]){
    await assert.rejects(rooms.enter._handler(guest,{setup:{...setup,rules:{...setup.rules,...patch}}}));
  }
  await assert.rejects(rooms.enter._handler(guest,{setup:{...setup,game:'empires'}}));
  const rules={credits:115,ore:16,rounds:120,career:false,difficulty:1};
  for(const patch of [{credits:20000},{ore:-1},{rounds:241}]){
    await assert.rejects(rooms.enter._handler(guest,{setup:{...setup,game:'empires',rules:{...rules,...patch}}}));
  }
  assert.equal(await rooms.resume._handler(guest,{}),null);
});

const profile=ctx=>players.profile._handler(ctx,{});
const train=(ctx,key)=>players.trainSkill._handler(ctx,{key});

test('S1 expired seats can move on before cleanup without losing their new room',async t=>{
  const {host,guest,setup,join,control,watch,room,advance}=await lobby(t);
  await join(guest);
  advance(31*60*1000);
  assert.equal(await rooms.resume._handler(host,{}),null);
  assert.equal(await watch(guest),null);
  await assert.rejects(control(host,'ping'),/expired/i);
  const code=await rooms.enter._handler(host,{setup});
  await rooms.enter._handler(guest,{code});
  await rooms.clean._handler(host,{});
  assert.equal(await room(),null);
  for(const ctx of [host,guest])assert.equal((await rooms.resume._handler(ctx,{})).code,code);
});

test('expired battles do not reserve live capacity or fill a new order queue',async t=>{
  const {host,account,setup,code,control,room,advance,publish,scheduled}=await lobby(t,'abner',false);
  await control(host,'start');
  await publish();
  const {serial}=await room();
  const order={code,serial,op:'stop',args:[1]};
  for(let i=0;i<32;i++) {
    if(i%8===0) advance(1100);
    await battle.send._handler(host,order);
  }
  await assert.rejects(battle.send._handler(host,order),/previous orders/i);
  for(let i=0;i<7;i++) {
    const other=await account('Trainee '+i);
    const invite=await rooms.enter._handler(other,{setup});
    await rooms.control._handler(other,{code:invite,op:'start',serial:0});
  }
  const waiting=await account('Waiting');
  const invite=await rooms.enter._handler(waiting,{setup});
  await assert.rejects(rooms.control._handler(waiting,{code:invite,op:'start',serial:0}),/slots are busy/i);
  advance(121000);
  const fresh=await rooms.enter._handler(host,{setup});
  await rooms.control._handler(host,{code:fresh,op:'start',serial:0});
  const match=scheduled.at(-1);
  await battle.commit._handler(host,{...match,views:[JSON.stringify({winner:-1})],acks:[]});
  const id=await battle.send._handler(host,{...order,code:fresh,serial:match.serial});
  await battle.commit._handler(host,{...match,views:[],acks:[],abort:true});
  assert.ok(JSON.parse(await battle.reply._handler(host,{id})).error);
  assert.deepEqual((await profile(host)).recent,[]);
});

test('a pre-upgrade runner hands off its journal once without a tail',async t=>{
  const {host,control,scheduled,publish}=await lobby(t);
  await control(host,'practice');
  const initial=scheduled[0];
  await publish();
  const history=new Uint8Array([1]).buffer;
  const result=await battle.commit._handler(host,{...initial,views:[],acks:[],history});
  assert.equal(result.stop,true);
  assert.deepEqual(scheduled,[initial,initial]);
  assert.deepEqual((await battle.load._handler(host,scheduled[1])).history,history);
});

test('live battle keeps publishing until an atomic handoff and rejects stale runners',async t=>{
  const {host,control,room,scheduled,publish,watch,guest,join,code}=await lobby(t);
  await control(host,'practice');
  const current=scheduled[0];
  await publish();
  const commit=(ref,extra={})=>battle.commit._handler(host,{...ref,views:[],acks:[],...extra});
  const tick=n=>new Uint8Array([n]).buffer;
  const state=n=>[JSON.stringify({winner:-1,time:n})];
  assert.equal((await commit(current,{history:tick(1),tail:tick(2),views:state(195)})).stop,false);
  const next=scheduled[1];
  assert.equal(next.runner,1);
  assert.deepEqual((await battle.load._handler(host,next)).history,tick(1));
  const order=await battle.send._handler(host,{code,serial:current.serial,op:'stop',args:[1]});
  const before=await commit(current,{tail:tick(3),views:state(198)});
  assert.equal(before.stop,false);
  assert.equal(before.jobs[0].id,order);
  assert.deepEqual(await battle.takeOver._handler(host,next),tick(3));
  assert.equal(await battle.takeOver._handler(host,next),null);
  assert.equal((await commit(current,{acks:[{id:order,text:'{}'}],abort:true})).stop,true);
  assert.equal((await room()).phase,'running');
  assert.equal((await commit(next,{views:state(198)})).jobs[0].id,order);
  await commit(next,{acks:[{id:order,text:'{"ok":true}'}],views:state(199)});
  assert.equal(await battle.reply._handler(host,{id:order}),'{"ok":true}');
  await join(guest);
  assert.equal((await watch(host)).data,undefined);
  assert.equal((await commit(next,{views:state(200)})).stop,true);
  assert.equal((await room()).phase,'lobby');
});

test('S2 an old remove click cannot kick a replacement guest or bypass a human-only start',async t=>{
  const {host,guest,account,join,watch,control,room,scheduled}=await lobby(t);
  await assert.rejects(control(host,'start'),/invite|open seat/i);
  await join(guest);
  const stale=(await watch(host)).room.players[1].guest;
  assert.ok(stale);
  await control(guest,'leave');
  const replacement=await account('Casey');
  await join(replacement);
  await assert.rejects(control(host,'remove',{index:1,guest:stale}),/changed/i);
  assert.equal((await watch(replacement)).room.seat,1);
  await assert.rejects(control(host,'start'),/ready/i);
  await control(replacement,'ready',{ready:true});
  await control(host,'start');
  assert.equal((await room()).phase,'starting');
  assert.equal(scheduled.length,1);
});

for (const game of ['abner','empires']) {
  test(game+' solo matches grant no multiplayer XP',async t=>{
    const {host,control,publish}=await lobby(t,game,false);
    await control(host,'start');
    await publish();
    await publish(0);
    const p=await profile(host);
    assert.equal(p.recent[0].humans,1);
    assert.equal(p.career.xp,0);
    assert.equal(p.career.unspent,0);
  });

  test(game+' human matches award win, loss and draw XP and fund all three skills',async t=>{
    const {host,guest,join,control,publish,advance,setup,db}=await lobby(t,game);
    await join(guest);
    async function finish(winner) {
      await control(guest,'ready',{ready:true});
      await control(host,'start');
      await publish();
      await publish(winner);
      await control(host,'reset');
      advance(31000);
      await control(host,'ping');
    }
    await finish(0);
    const win=await profile(host),loss=await profile(guest);
    assert.equal(win.career.xp,100);
    assert.equal(win.career.level,2);
    assert.equal(win.career.unspent,1);
    assert.equal(loss.career.xp,50);
    assert.equal(loss.career.unspent,0);
    await assert.rejects(train(guest,'industry'),/skill point/i);
    await finish(4); // The engine draw code can exceed the room's seat count.
    assert.equal((await profile(host)).career.xp,175);
    assert.equal((await profile(guest)).career.xp,125);
    await finish(0);
    await finish(0);
    for (const key of ['logistics','industry','commerce']) await train(host,key);
    assert.deepEqual((await profile(host)).career,{
      xp:375,level:4,unspent:0,skills:{logistics:1,industry:1,commerce:1}
    });
    await assert.rejects(train(host,'commerce'),/skill point/i);
    assert.deepEqual((await profile(guest)).career.skills,{logistics:0,industry:0,commerce:0});

    // Seats snapshot the account's ranks when joining. The engine receives
    // only game-specific skills, and only if the host has opted in.
    await control(host,'close');
    for (const career of [false,true]) {
      const code=await rooms.enter._handler(host,{setup:{...setup,rules:{...setup.rules,career}}});
      await rooms.enter._handler(guest,{code});
      const r=await db.get((await players.player(host)).room);
      const n=Number(career);
      const ranks=game==='abner'?[n,0,0,0]:[n,n,0,0,0,0,0,0];
      assert.deepEqual(engine.init(r).split(' ').slice(-ranks.length).map(Number),ranks);
      await rooms.control._handler(host,{code,op:'close',serial:r.serial});
    }
  });

  for (const phase of ['starting','running','finished']) {
    test(game+' human arrival during '+phase+' practice discards the session and rejects stale orders',async t=>{
      const {host,guest,control,join,watch,room,publish,scheduled,db,id,code}=await lobby(t,game);
      await control(host,'practice');
      const practice=scheduled[0];
      assert.equal(practice.id,id);
      assert.equal((await watch(host)).room.practice,true);
      assert.equal((await room()).seats.length,1);
      if (phase!=='starting') await publish();
      let pending;
      if (phase!=='starting' && game==='abner') {
        pending=await battle.send._handler(host,{code,serial:practice.serial,op:'stop',args:[1]});
        assert.ok(await db.get(pending));
      }
      if (phase==='finished') await publish(0);
      assert.equal((await room()).phase,phase);
      if (phase!=='starting') assert.ok((await watch(host)).data);
      assert.equal(await join(guest),code);
      await assert.rejects(control(host,'close',{serial:practice.serial}),/changed/);
      const fresh=await watch(guest);
      assert.equal(fresh.room.phase,'lobby');
      assert.equal(fresh.room.seat,1);
      assert.equal(fresh.room.players.some(p=>p.ai),false);
      assert.equal(fresh.data,undefined);
      assert.equal((await watch(host)).data,undefined);
      assert.equal(fresh.room.practice,false);
      assert.notEqual(fresh.room.serial,practice.serial);
      if (pending) assert.equal(await db.get(pending),null);
      await assert.rejects(control(guest,'practice'),/owner/i);
      await assert.rejects(control(host,'practice'),/alone/i);
      await control(guest,'ready',{ready:true});
      await control(host,'start');
      assert.notEqual((await room()).serial,practice.serial);

      // A delayed scheduler callback must not initialize or end the new game.
      if (game==='abner') {
        assert.equal(await battle.load._handler(host,practice),null);
        const stale=await battle.commit._handler(host,{...practice,views:[],acks:[],abort:true});
        assert.equal(stale.stop,true);
      } else {
        await campaign.start._handler(host,practice);
      }
      assert.equal((await room()).phase,'starting');
      await publish();
      const old={code,serial:practice.serial};
      if (game==='abner') {
        await assert.rejects(battle.send._handler(host,{...old,op:'stop',args:[1]}),/match unavailable/i);
      } else {
        await assert.rejects(campaign.order._handler(host,{...old,op:'end',args:[],round:4}),/match has ended/i);
      }
      const p=await profile(host);
      assert.equal(p.career.xp,0);
      assert.deepEqual(p.recent,[]);
      assert.deepEqual(p.stats,[]);
      await publish(0);
      assert.equal((await profile(host)).career.xp,100);
      assert.equal((await profile(guest)).career.xp,50);
    });
  }
}
