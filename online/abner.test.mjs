// Build first with online/build-abner.ps1. Run with Node 24 or Node 22.18+
// (native TypeScript stripping): node --test online/abner.test.mjs
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import test from 'node:test';
import {deflateRawSync} from 'node:zlib';
import {engine, init} from './convex/engine.ts';

const bytes = readFileSync(new URL('./convex/abner.wasm', import.meta.url));
const module = new WebAssembly.Module(bytes);

function game(map, humans) {
  const room = {settings:{game:'abner', slots:4, map}, seats:Array(humans), seed:42};
  const reactor = engine(module);
  const run = line => JSON.parse(reactor.run(line));
  assert.deepEqual(run(init(room)), {ok:true, ticks:0, winner:-1});
  return run;
}

test('every Frontier map fits one compressed frame and exposes four separate starting armies', () => {
  const names = new Set();
  for (let i=0; i<12; ++i) {
    const run = game(i,4);
    const map = run('0 map');
    names.add(map.name);
    assert.equal(map.starts.length,4);
    assert.equal(map.terrain.length,map.width*map.height);
    assert.equal(map.heights.length,map.terrain.length);
    assert.ok(deflateRawSync(JSON.stringify(map),{level:1}).length < 1_000_000,map.name);
    const ids = new Set();
    for (let seat=0; seat<4; ++seat) {
      const state = run(seat+' state');
      assert.equal(state.posts.length,10);
      assert.equal(state.units.length,1);
      assert.equal(state.units[0].side,seat);
      assert.equal(state.units[0].k,14);
      ids.add(state.units[0].id);
    }
    assert.equal(ids.size,4);
  }
  assert.equal(names.size,12);
});

test('one seat cannot train for another or create an escort cycle', () => {
  const run = game(0,2);
  const hq = run('0 state').units[0];
  const catalog = run('0 catalog').kinds;
  const engineer = catalog[hq.k].train.find(k => /engineer/i.test(catalog[k].name));
  assert.notEqual(engineer,undefined);
  assert.match(run('1 train '+hq.id+' '+engineer+' 3').error,/own active/i);
  assert.ok(run('2 state').error); // Computer seats cannot issue requests.
  assert.ok(run('-1 step 21').error);
  assert.equal(run('0 train '+hq.id+' '+engineer+' 3').accepted,3);
  for (let i=0; i<20; ++i) run('-1 step 20');
  const crew = run('0 state').units.filter(u => u.side===0 && u.k===engineer);
  assert.equal(crew.length,3);
  const [a,b,c] = crew.map(u => u.id);
  assert.equal(run('0 follow '+[a,b,c].join(' ')).accepted,2);
  assert.match(run('0 follow '+b+' '+a).error,/loop/i);
  assert.ok(run('1 stop '+b).error);
  run('-1 step 20');
  assert.deepEqual(run('0 state').units.filter(u => u.follow===a).map(u => u.id),[b,c]);
  assert.equal(run('0 stop '+b+' '+c).accepted,2);
  assert.ok(run('0 state').units.every(u => !u.follow));
});

test('the accepted-order journal survives two hosted action boundaries', () => {
  const fresh = () => game(0,2);
  const live = fresh(), journal = [];
  const hq = live('0 state').units[0];
  const engineer = live('0 catalog').kinds[hq.k].train.find(k => /engineer/i.test(live('0 catalog').kinds[k].name));
  const step = (run,n) => {
    while (n>0) {
      const count = Math.min(20,n);
      assert.ok(run('-1 step '+count).ok);
      n -= count;
    }
  };
  let tick = 0;
  for (const target of [4200,8400]) {
    step(live,7); tick+=7;
    const command = '0 train '+hq.id+' '+engineer+' 1';
    assert.ok(live(command).ok);
    journal.push([tick,command]);
    while (tick < target) {
      const count=Math.min(4,target-tick);
      step(live,count); tick+=count;
    }
    const replay = fresh();
    let pos = 0;
    for (const [at,order] of journal) {
      step(replay,at-pos);
      assert.ok(replay(order).ok);
      pos=at;
    }
    step(replay,tick-pos);
    for (const seat of [0,1]) assert.deepEqual(replay(seat+' state'),live(seat+' state'));
  }
});

// The regular command API deliberately has no access to raw memory. Test
// instance handoff separately, entirely in process and with the same module.
function instance() {
  const wasi = {};
  for (const {module:name, name:method} of WebAssembly.Module.imports(module)) {
    assert.equal(name,'wasi_snapshot_preview1');
    wasi[method] = () => { throw Error('Unexpected host call '+method); };
  }
  const api = new WebAssembly.Instance(module,{wasi_snapshot_preview1:wasi}).exports;
  api._initialize();
  function run(line) {
    new TextEncoder().encodeInto(line+'\0',new Uint8Array(api.memory.buffer,api.input(),8192));
    const start = api.run();
    const raw = new Uint8Array(api.memory.buffer);
    const end = raw.indexOf(0,start);
    assert.ok(start>0 && end>start);
    const result = JSON.parse(new TextDecoder().decode(raw.subarray(start,end)));
    assert.ok(!result.error,result.error);
    return result;
  }
  return {memory:api.memory,run};
}

test('a memory handoff at 200s preserves a Starfall battle through its 600s result', () => {
  assert.ok(bytes.length < 3*1024*1024);
  const a = instance();
  a.run('-1 init 4 1 11 52');
  for (let i=0; i<200; ++i) a.run('-1 step 20');
  const b = instance();
  const pages = (a.memory.buffer.byteLength-b.memory.buffer.byteLength)/65536;
  if (pages>0) b.memory.grow(pages);
  new Uint8Array(b.memory.buffer).set(new Uint8Array(a.memory.buffer));
  assert.deepEqual(b.run('0 state'),a.run('0 state'));
  for (let i=0; i<400; ++i) {
    assert.deepEqual(b.run('-1 step 20'),a.run('-1 step 20'));
    if (i%10===0) assert.deepEqual(b.run('0 state'),a.run('0 state'));
  }
  const final = a.run('0 state');
  assert.deepEqual(b.run('0 state'),final);
  assert.equal(final.ticks,12000);
  assert.ok(final.winner>=0 && final.winner<=4);
  assert.ok(b.memory.buffer.byteLength<64*1024*1024);
});
