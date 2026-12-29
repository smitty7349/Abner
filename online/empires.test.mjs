// Run after build-empires.ps1 with a Node version supporting TypeScript stripping.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { engine, init } from './convex/engine.ts';

const module = new WebAssembly.Module(readFileSync(new URL('./convex/empires.wasm', import.meta.url)));
const run = (world, command) => JSON.parse(world.run(command));

test('Empires restores private views, queues and turn ownership on each world size', () => {
  for (let map = 0; map < 5; map++) {
    const world = engine(module);
    const room = {settings:{game:'empires', slots:4, map, climate:map%3}, seats:Array(2), seed:53012};
    assert.deepEqual(run(world,init(room)), {});
    const start = run(world,'0 state');
    assert.notEqual(start.capital,run(world,'1 state').capital);
    assert.ok(run(world,'1 end').error);
    assert.ok(run(world,'2 state').error);
    const job = run(world,'0 build '+start.capital).items.find(i => i.op==='enqueue'&&!i.disabled);
    assert.ok(job);
    assert.ok(!run(world,'0 enqueue '+job.a+' '+job.b).error);
    const badSave = world.save().slice(0,-1);
    assert.throws(() => engine(module).restore(badSave));
    for (let i = 0; i < 4; i++) {
      const saved = world.save();
      assert.ok(saved.byteLength < 1_000_000);
      const restored = engine(module);
      restored.restore(saved);
      for (const seat of [0,1]) assert.equal(world.run(seat+' state'),restored.run(seat+' state'));
      const command = run(world,'0 state').active+' end';
      assert.equal(world.run(command),restored.run(command));
      assert.deepEqual(world.save(),restored.save());
    }
    assert.equal(run(world,'0 state').round,3);
  }
});

test('a two-human campaign records a result after 120 rounds without an uploaded score', () => {
  const world = engine(module);
  world.run('-1 init 2 2 0 123 0');
  const start=run(world,'0 state');
  assert.deepEqual([start.money,start.ore,start.difficulty,start.roundLimit],[115,16,1,120]);
  assert.equal(new DataView(world.save()).getUint32(0,true),0x454d5001);
  for (let turn=0; turn<240; turn++) {
    assert.ok(!run(world,turn%2+' end').error);
  }
  const first=run(world,'0 state'),second=run(world,'1 state');
  assert.ok(first.winner>=0 && first.winner<=2);
  assert.equal(first.winner,second.winner);
  assert.ok(run(world,'0 end').error);
});

test('custom campaigns persist both the round limit and AI level across turns', () => {
  for (const [difficulty,credits,ore,limit] of [[0,250,50,60],[1,500,100,180],[2,1000,200,240]]) {
    let world=engine(module);
    assert.deepEqual(run(world,`-1 init 2 2 0 123 0 ${difficulty} ${credits} ${ore} ${limit}`),{});
    for (const seat of [0,1]) {
      const view=run(world,seat+' state');
      assert.deepEqual([view.money,view.ore,view.difficulty,view.roundLimit],[credits,ore,difficulty,limit]);
    }
    assert.match(run(world,'0 victory').detail,new RegExp('round '+limit+'\\b'));
    for (let turn=0;turn<limit*2;turn++) {
      if (turn===limit) {
        const next=engine(module);
        next.restore(world.save());
        assert.equal(next.run('0 state'),world.run('0 state'));
        world=next;
      }
      assert.ok(!run(world,turn%2+' end').error);
    }
    const view=run(world,'0 state');
    assert.equal(view.round,limit);
    assert.equal(view.winner,2);
    assert.ok(run(world,'0 end').error);
  }
});

test('career bonuses round up once per human nation and never change AI balances', () => {
  const game=(humans,ranks)=>{
    const world=engine(module);
    assert.deepEqual(run(world,`-1 init 4 ${humans} 0 123 0 2 115 16 180 ${ranks}`),{});
    return world;
  };
  const ranks='1 1 0 10 10 0 3 5';
  const world=game(4,ranks),restored=engine(module);
  restored.restore(world.save());
  for (const [seat,expected] of [[117,17],[115,18],[127,16],[119,17]].entries()) {
    const view=run(restored,seat+' state');
    assert.deepEqual([view.money,view.ore],expected);
    assert.equal(world.run(seat+' state'),restored.run(seat+' state'));
  }
  const mixed=game(2,ranks),neutral=game(2,'1 1 0 10 0 0 0 0');
  assert.deepEqual(mixed.save(),neutral.save());
  for (const cmd of ['0 end','1 end']) assert.ok(!run(mixed,cmd).error);
  assert.equal(run(mixed,'0 state').round,2);
});

test('online room rules apply career skills only when enabled', () => {
  const seats=[{skills:{commerce:3,industry:1,logistics:10}},{skills:{commerce:0,industry:10,logistics:1}}];
  for (const career of [true,false]) {
    const rules={career,difficulty:0,credits:250,ore:50,rounds:60};
    const settings={game:'empires',slots:3,map:1,climate:2,rules};
    const world=engine(module);
    assert.deepEqual(run(world,init({seats,settings,seed:123})),{});
    for (const [seat,bonus] of [[258,51],[250,55]].entries()) {
      const view=run(world,seat+' state');
      assert.deepEqual([view.money,view.ore],career?bonus:[250,50]);
      assert.deepEqual([view.difficulty,view.roundLimit],[0,60]);
    }
  }
});

test('malformed campaign settings are rejected before a match can start', () => {
  const world=engine(module);
  for (const tail of ['3 115 16 120','1 0 16 120','1 115 55 120','1 115 16 45',
    '1 115 16 120 0 0','1 115 16 120 0 0 0 11 0 0 0 0','1 115 16 120 0 -1 0 0 0 0 0 0']) {
    assert.ok(run(world,'-1 init 2 2 0 123 0 '+tail).error);
  }
  assert.deepEqual(run(world,'-1 init 2 2 0 123 0'),{});
});
