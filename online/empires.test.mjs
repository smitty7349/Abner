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
  for (let turn=0; turn<240; turn++) {
    assert.ok(!run(world,turn%2+' end').error);
  }
  const first=run(world,'0 state'),second=run(world,'1 state');
  assert.ok(first.winner>=0 && first.winner<=2);
  assert.equal(first.winner,second.winner);
  assert.ok(run(world,'0 end').error);
});
