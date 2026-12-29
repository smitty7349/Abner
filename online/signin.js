import { ConvexClient } from 'convex/browser';
import { createAuthClient } from 'better-auth/client';
import { emailOTPClient } from 'better-auth/client/plugins';
import { convexClient, crossDomainClient } from '@convex-dev/better-auth/client/plugins';
import { api } from './convex/_generated/api';
import { portal } from './portal.js';

const unavailable = 'Email sign-in is offline. The host needs to enable email delivery before players can join.';
const connection = 'Could not reach the account service. Check your connection and try again.';
const sessionChange = 'abner.account.changed';

// Keep provider errors and request details out of the game UI.
async function send(request, fallback) {
  let response;
  try { response = await request(); }
  catch { throw Error(connection); }
  const {data, error} = response;
  if (!error) return data;
  if (error.status === 429) throw Error('Too many attempts. Wait a minute before trying again.');
  if (error.code === 'INVALID_OTP') throw Error('That code did not match. Check your latest email.');
  if (error.code === 'OTP_EXPIRED') throw Error('That code has expired. Request a new code.');
  if (error.code === 'TOO_MANY_ATTEMPTS') throw Error('Request a new code to try again.');
  throw Error(fallback);
}

export async function boot(start) {
  let auth, client, unsubscribe, closed = false, signedIn = false;
  const view = portal({
    start: profile => start(client, profile),
    async requestCode(email) {
      await send(() => auth.emailOtp.sendVerificationOtp({email, type: 'sign-in'}),
        'Could not send a sign-in code. Check the address or try again later.');
    },
    async verifyCode(email, code) {
      await send(() => auth.signIn.emailOtp({email, otp: code}), 'Could not verify this code. Try another code.');
      notifyTabs();
      connect();
    },
    async setName(name) {
      try { await client.mutation(api.players.name, {name}); }
      catch (err) {
        throw Error(typeof err.data === 'string' ? err.data : 'Could not save that name. Try a different one.');
      }
    },
    async trainSkill(key) {
      try { await client.mutation(api.players.trainSkill, {key}); }
      catch (err) {
        throw Error(typeof err.data === 'string' ? err.data : 'Could not train this skill. Try again.');
      }
    },
    async signOut() {
      if (closed) return;
      await send(() => auth.signOut(), 'Sign-out failed. Check the connection and try again.');
      closed = true;
      unsubscribe?.();
      notifyTabs();
      await client.close();
      location.reload();
    },
  });

  function notifyTabs() {
    localStorage.setItem(sessionChange, String(Date.now()));
  }
  const changed = () => {
    if (closed) return;
    closed = true;
    unsubscribe?.();
    void client.close();
    location.reload();
  };

  async function fetchToken() {
    // A null token tells Convex to clear the session. Preserve the match
    // across Wi-Fi loss and retry until the service can confirm its status.
    for (let delay=750; !closed; delay=Math.min(delay*2,10000)) {
      try {
        const res = await auth.convex.token({fetchOptions: {throw: false}});
        if (res.data?.token) return res.data.token;
        if (!res.error || [401,403].includes(res.error.status)) return null;
      } catch { /* transient network error */ }
      await new Promise(resolve=>setTimeout(resolve,delay));
    }
    return null;
  }

  // Subscribe only after Convex has confirmed the token. No account key or
  // player ID from the browser is used to look up the profile.
  function connect() {
    clearTimeout(timeout);
    timeout = setTimeout(() => view.error(connection), 20000);
    client.setAuth(fetchToken, authenticated => {
      if (closed) return;
      if (!authenticated) {
        if (unsubscribe) return changed();
        clearTimeout(timeout);
        view.update(null);
        view.error('Could not restore your session. Reload and try again.');
        return;
      }
      unsubscribe?.();
      unsubscribe = client.onUpdate(api.players.profile, {}, profile => {
        clearTimeout(timeout);
        if (closed) return;
        if (!profile) {
          if (signedIn) return changed();
          return view.error('Your session has expired. Reload to request a new code.');
        }
        signedIn = true;
        view.update(profile);
      }, () => {
        clearTimeout(timeout);
        if (!closed) view.error('Could not load your player record. Reload to try again.');
      });
    });
  }

  let timeout = setTimeout(() => view.error(connection), 20000);
  try {
    client = new ConvexClient(process.env.CONVEX_URL);
    auth = createAuthClient({
      baseURL: process.env.CONVEX_SITE_URL,
      plugins: [convexClient(), crossDomainClient({storagePrefix: 'abner', disableCache: true}), emailOTPClient()],
      fetchOptions: {timeout: 15000},
    });
    window.addEventListener('storage', event => {
      if (event.key === sessionChange || event.key === null) changed();
    });
    if (auth.getCookie() && (await send(() => auth.getSession(), connection))?.session) {
      connect();
      return;
    }
    const ready = await client.query(api.players.emailReady, {});
    clearTimeout(timeout);
    if (ready) view.update(null);
    else view.unavailable(unavailable);
  } catch {
    clearTimeout(timeout);
    view.error(connection);
  }
}
