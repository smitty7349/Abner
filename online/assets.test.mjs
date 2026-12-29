import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync, readdirSync} from 'node:fs';
import {gunzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';

const read=name=>readFileSync(new URL(name,import.meta.url));
test('the browser decodes the exact roster from a cacheable URL',()=>{
  const files=readdirSync(new URL('dist/',import.meta.url));
  const matches=files.filter(n=>n.startsWith('roster'));
  assert.equal(matches.length,1);
  const compressed=read('dist/'+matches[0]);
  const hash=createHash('sha256').update(compressed).digest('hex').slice(0,16);
  assert.equal(matches[0],'roster-'+hash+'.gz');
  assert.ok(read('dist/worlds.js').includes(matches[0]));
  const original=read('../build/web/roster.bin');
  assert.deepEqual(gunzipSync(compressed),original);
  assert.ok(compressed.length<original.length/3);
  assert.ok(files.every(n=>n==='.vercel'||n==='vercel.json'||/^[a-z0-9-]+\.(js|css|gz|html|svg)$/.test(n)));
});

test('the static browser and its security policy point to the same backend',()=>{
  const bundle=read('dist/worlds.js').toString();
  const policy=JSON.parse(read('dist/vercel.json')).headers[0].headers.find(h=>h.key==='Content-Security-Policy').value;
  const origin=bundle.match(/https:\/\/[a-z0-9-]+\.convex\.cloud/)?.[0];
  assert.ok(origin);
  for(const host of [origin,origin.replace('.cloud','.site'),origin.replace('https','wss')])assert.ok(policy.includes(host));
  assert.ok(!bundle.includes('RESEND_API_KEY'));
});
