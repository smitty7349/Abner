// node --test online/signin.test.mjs
import {strict as assert} from 'node:assert';
import test from 'node:test';
import {fileURLToPath} from 'node:url';
import {runInNewContext} from 'node:vm';
import {build} from 'esbuild';

// Use the installed Better Auth client and cross-domain plugin. Only the UI
// and Convex subscription are stubbed. No browser profile or network is used.
const {outputFiles} = await build({
  entryPoints: [fileURLToPath(new URL('./signin.js', import.meta.url))],
  bundle: true, write: false, format: 'cjs', platform: 'browser',
  define: {
    'process.env.CONVEX_URL': '"https://test.invalid"',
    'process.env.CONVEX_SITE_URL': '"https://test.invalid"',
  },
  plugins: [{
    name: 'offline',
    setup(builder) {
      builder.onResolve({filter: /^(convex\/browser|\.\/portal\.js|\.\/convex\/_generated\/api)$/},
        ({path}) => ({path, namespace: 'offline'}));
      builder.onLoad({filter: /.*/, namespace: 'offline'}, () => ({contents: `
        export function portal(adapter) { globalThis.adapter = adapter; return {error: message => { throw Error(message); }}; }
        export class ConvexClient {
          setAuth() {}
          close() { globalThis.closes++; }
        }
        export const api = {};
      `}));
    },
  }],
});

const cookie = token => JSON.stringify({'better-auth.session_token': {value: token, expires: null}});
async function browser(reply) {
  const storage = new Map([['abner_cookie', cookie('original')]]);
  const requests = [];
  const env = {
    module: {}, window: {addEventListener() {}}, closes: 0, reloads: 0,
    location: {reload() { env.reloads++; }},
    localStorage: {
      getItem: key => storage.get(key) ?? null,
      setItem: (key, value) => storage.set(key, value),
      removeItem: key => storage.delete(key),
    },
    URL, URLSearchParams, Headers, Request, Response, AbortController, AbortSignal,
    TextEncoder, TextDecoder, FormData, Blob, fetch: async (url, options) => {
      const path = new URL(url).pathname;
      if (path === '/api/auth/get-session') return Response.json({session: {}, user: {}});
      assert.equal(path, '/api/auth/sign-out');
      requests.push(new Headers(options.headers).get('better-auth-cookie'));
      return reply(storage);
    },
    setTimeout: (...args) => setTimeout(...args).unref(), clearTimeout, queueMicrotask,
  };
  runInNewContext(outputFiles[0].text, env);
  await env.module.exports.boot();
  return {env, storage, requests, signOut: env.adapter.signOut};
}

const success = () => Response.json({success: true}, {headers: {
  'set-better-auth-cookie': 'better-auth.session_token=; Max-Age=0; Path=/',
}});
const unavailable = () => Response.json({message: 'unavailable'}, {status: 503});

test('a failed sign-out leaves the original session available for a real retry', async () => {
  let first = true;
  const {signOut, storage, requests, env} = await browser(() => {
    if (first) { first = false; return unavailable(); }
    return success();
  });
  await assert.rejects(signOut, /Sign-out failed/);
  assert.deepEqual([...storage], [['abner_cookie', cookie('original')]]);
  assert.equal(env.closes + env.reloads, 0);
  await signOut();
  assert.deepEqual(requests, Array(2).fill('better-auth.session_token=original'));
  assert.equal(storage.has('abner_cookie'), false);
  assert.equal(storage.has('abner.account.changed'), true);
  assert.equal(env.closes, 1);
  assert.equal(env.reloads, 1);
});

test('a dropped connection and an unconfirmed response both leave the session intact', async () => {
  const {signOut, storage, requests, env} = await browser(() => {
    if (requests.length === 1) throw Error('offline');
    return Response.json({success: false});
  });
  await assert.rejects(signOut, /Could not reach the account service/);
  await assert.rejects(signOut, /Sign-out failed/);
  assert.deepEqual(requests, Array(2).fill('better-auth.session_token=original'));
  assert.deepEqual([...storage], [['abner_cookie', cookie('original')]]);
  assert.equal(env.closes + env.reloads, 0);
});

test('a missing session cannot send an anonymous sign-out that reports success', async () => {
  const {signOut, storage, requests} = await browser(success);
  storage.delete('abner_cookie');
  await assert.rejects(signOut, /session changed/);
  assert.deepEqual(requests, []);
  assert.equal(storage.size, 0);
});

for (const response of [unavailable, success]) {
  test('a JWT refresh during sign-out keeps the same session on ' + response.name, async () => {
    const refreshed = JSON.stringify({
      'better-auth.convex_jwt': {value: 'refreshed', expires: null},
      ...JSON.parse(cookie('original')),
    });
    let first = true;
    const {signOut, storage, requests, env} = await browser(store => {
      if (!first) return success();
      first = false;
      store.set('abner_cookie', refreshed);
      return response();
    });
    if (response === unavailable) {
      await assert.rejects(signOut, /Sign-out failed/);
      assert.equal(env.closes + env.reloads, 0);
      assert.deepEqual([...storage], [['abner_cookie', refreshed]]);
    }
    await signOut();
    assert.equal(requests.length, response === unavailable ? 2 : 1);
    assert.match(requests.at(-1), /better-auth\.session_token=original/);
    assert.equal(storage.has('abner_cookie'), false);
    assert.equal(storage.has('abner.account.changed'), true);
    assert.equal(env.closes, 1);
    assert.equal(env.reloads, 1);
  });

  test('another tab’s sign-in survives a pending sign-out returning ' + response.name, async () => {
    const {signOut, storage, requests} = await browser(store => {
      store.set('abner_cookie', cookie('replacement'));
      return response();
    });
    if (response === unavailable) await assert.rejects(signOut);
    else await signOut();
    assert.deepEqual(requests, ['better-auth.session_token=original']);
    assert.deepEqual([...storage], [['abner_cookie', cookie('replacement')]]);
  });
}
